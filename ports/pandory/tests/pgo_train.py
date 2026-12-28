#!/usr/bin/env python3
"""Plays races with the instrumented build under qemu, a few at a time, and gathers the counts (.gcda) of all runs in <work>/gcda.
usage: pgo_train.py <Spaghettify> <shim-arm.so> <folder with the .o2r files> <work folder>"""
import concurrent.futures as cf, os, shutil, subprocess, sys
exe, shim, data, work = map(os.path.abspath, sys.argv[1:5]); PDX = os.environ.get("PDX", "/opt/pandorydx")
# players, tracks: every Grand Prix track with two players and with one (RUNS="2:4,1:0" in the environment: only those)
RUNS = [tuple(map(int, x.split(":"))) for x in os.environ["RUNS"].split(",")] if os.environ.get("RUNS") else [(p, t) for p in (2, 1) for t in range(16)]
END = int(os.environ.get("END", 4200))
def tap(f, k, n=6): return [(f, k, "d"), (f + n, k, "u")]
def keys(p):
    k = tap(300, 30) + (tap(420, 79) if p == 2 else [])
    for f in range(500, 1700, 70): k += tap(f, 4) + (tap(f + 20, 14) if p == 2 else [])
    for f in range(2300, END - 60, 150): k += tap(f, 7) + (tap(f + 70, 17) if p == 2 else [])   # items
    k += [(END, 30, "d"), (END + 10, 7, "d")]                                                    # Start + 4: a clean exit writes the counts
    return ";".join("%d:%d:%s" % x for x in sorted(k))
def one(r):
    p, t = r; d = os.path.join(work, f"run-{p}p-{t}"); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in ("mk64.o2r", "spaghetti.o2r"): os.symlink(os.path.join(data, f), os.path.join(d, f))
    env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_PROFILE="1", SPAGHETTIKART_AUTODRIVE="1",
               SPAGHETTIKART_TRACK=str(t), KEYS=keys(p), LAST=str(END + 600), GCOV_PREFIX=os.path.join(work, "gcda"),
               SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="disk", SDL_DISKAUDIOFILE="/dev/null")
    with open(os.path.join(d, "out.log"), "wb") as o:
        try: rc = subprocess.run(["qemu-arm-static", "-L", PDX + "/ports/.sysroot", "-E", "LD_LIBRARY_PATH=" + PDX + "/libraries_from_pandoradx", "-E", "LD_PRELOAD=" + shim, exe], cwd=d, env=env, stdout=o, stderr=o, timeout=400).returncode
        except subprocess.TimeoutExpired: rc = "timeout"
    log = open(os.path.join(d, "out.log"), errors="replace").read(); n = sum("state 4" in l for l in log.split("\n"))
    ok = rc == 0 and n > 5 and "quitting" in log and "shim: last frame" not in log
    print("ok  " if ok else "FAIL", f"{p} player(s) track {t}: code {rc}, {n} race readings", flush=True); return ok
if __name__ == "__main__":
    shutil.rmtree(os.path.join(work, "gcda"), ignore_errors=True)
    with cf.ThreadPoolExecutor(int(os.environ.get("TRAIN_JOBS", 4))) as ex: ok = all(list(ex.map(one, RUNS)))   # runs merge their counts into the same files under a lock
    sys.exit(not ok)
