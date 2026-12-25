#!/usr/bin/env python3
"""Drives each Grand Prix track for a while in a test build and reports crashes, cost and memory.
usage: tracks_test.py <pc|arm> <Spaghettify> <shim.so> <folder with the .o2r files> <work folder> [players] [tracks: 0-7] [last frame]"""
import os, re, shutil, subprocess, sys, concurrent.futures as cf
kind = sys.argv[1]; exe, shim, data, work = map(os.path.abspath, sys.argv[2:6])
players = int(sys.argv[6]) if len(sys.argv) > 6 else 1
a, b = (sys.argv[7].split("-") * 2)[:2] if len(sys.argv) > 7 else (0, 15)
last = int(sys.argv[8]) if len(sys.argv) > 8 else 3300
PDX = os.environ.get("PDX", "/opt/pandorydx")
def tap(f, k, n=6): return [(f, k, "d"), (f + n, k, "u")]
def keys():
    k = tap(300, 30)
    if players == 1:
        for f in range(420, 1500, 70): k += tap(f, 4)
    else:
        k += tap(420, 79)                                       # two players
        for f in range(500, 1700, 70): k += tap(f, 4) + tap(f + 20, 14)
    k += [(1750, 4, "d"), (1750, 14, "d")] if players == 2 else [(1750, 4, "d")]
    for f in range(2300, last, 240): k += tap(f, 80, 30) + tap(f + 120, 79, 20) + (tap(f, 74, 30) + tap(f + 120, 77, 20) if players == 2 else [])
    return ";".join(f"{f}:{s}:{e}" for f, s, e in sorted(k))
def one(n):
    d = os.path.join(work, f"{kind}-{players}p-{n:02d}"); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in ("mk64.o2r", "spaghetti.o2r"): os.symlink(os.path.join(data, f), os.path.join(d, f))
    env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_WINDOW="1", SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_STATE="1",
               SPAGHETTIKART_PROFILE="1", SPAGHETTIKART_TRACK=str(n), KEYS=keys(), LAST=str(last))
    if kind == "arm":
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="disk", SDL_DISKAUDIOFILE="/dev/null")
        cmd = ["qemu-arm-static", "-L", PDX + "/ports/.sysroot", "-E", "LD_LIBRARY_PATH=" + PDX + "/libraries_from_pandoradx", "-E", "LD_PRELOAD=" + shim, exe]
    else:
        env.update(SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", LD_PRELOAD=shim, SHOTS=f"{last - 700}", SHOTDIR="."); cmd = [exe]
    try:
        p = subprocess.run(cmd, cwd=d, env=env, capture_output=True, timeout=100); rc = p.returncode; log = p.stderr.decode(errors="replace")
    except subprocess.TimeoutExpired as e: rc = "timeout"; log = (e.stderr or b"").decode(errors="replace")
    open(os.path.join(d, "out.log"), "w").write(log)
    name = re.search(r"test: track \d+, (\S+)", log); st = [dict(x.split("=") for x in l.split()[1:]) for l in log.split("\n") if re.match(r"STATE f=.* hud=-?\d+$", l)]
    race = [s for s in st if s["gs"] == "4" and s["race"] == "3"]
    prof = [l for l in log.split("\n") if re.match(r"profile: \d.*state 4", l)]
    val = lambda k: [float(re.search(k + r" ([\d.]+)", l)[1]) for l in prof if re.search(k + r" ([\d.]+)", l)]
    v = max((float(s["speed"]) for s in race), default=0); v2 = max((float(s["p2speed"]) for s in race), default=0)
    ok = rc == 0 and len(race) > 200 and v > 2 and (players == 1 or v2 > 2)
    tri = [int(re.search(r"(\d+) triangles", l)[1]) for l in prof]; dr = [int(re.search(r"(\d+) draws", l)[1]) for l in prof]
    avg = lambda x: sum(x) / len(x) if x else 0
    return ok, f"{'ok  ' if ok else 'FAIL'} {n:2d} {name[1] if name else '?':28s} rc={rc} race frames {len(race):4d} speed {v:.1f}" + (f"/{v2:.1f}" if players == 2 else "") + \
        f" | logic {avg(val('logic')):.1f} lists {avg(val('lists')):.1f} draw {avg(val('draw')):.1f} | draws {avg(dr):.0f} (max {max(dr, default=0)}) tris {avg(tri):.0f} (max {max(tri, default=0)}) | rss {max(val('rss'), default=0):.0f} sprites {max(val('sprites'), default=0):.1f} MB"
with cf.ThreadPoolExecutor(4) as ex: res = list(ex.map(one, range(int(a), int(b) + 1)))
print("\n".join(r[1] for r in res)); print("TRACKS", "OK" if all(r[0] for r in res) else "FAILED"); sys.exit(not all(r[0] for r in res))
