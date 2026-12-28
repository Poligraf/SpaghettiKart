#!/usr/bin/env python3
"""Two device test builds side by side under qemu: is what they send to GL identical, and what does a frame cost?
usage: compare_builds.py hash|time <build A> <build B> <shim-arm.so> <data folder[,data folder of B]> <work folder> <players:track,...>
qemu's times say which build does less work, not what the device's processor makes of it."""
import concurrent.futures as cf, os, re, resource, shutil, statistics as S, subprocess, sys
mode = sys.argv[1]; A, B, shim = map(os.path.abspath, sys.argv[2:5]); dataA, dataB = ([os.path.abspath(x) for x in sys.argv[5].split(",")] * 2)[:2]; work = os.path.abspath(sys.argv[6]); data = dataA; resource.setrlimit(resource.RLIMIT_CORE, (0, 0)); PDX = os.environ.get("PDX", "/opt/pandorydx"); END = int(os.environ.get("END", 3600)); TOL = 2e-5   # same textures, same number of values, same sum but for rounding, nothing infinite
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode = True; sys.argv[1:5] = [A, shim, data, work]
import pgo_train
pgo_train.END = END
def one(a):
    exe, tag, p, t = a; d = os.path.join(work, f"{mode}-{tag}-{p}p-{t}"); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in ("mk64.o2r", "spaghetti.o2r"): os.symlink(os.path.join(dataB if tag == "b" else dataA, f), os.path.join(d, f))
    env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_PROFILE="1", SPAGHETTIKART_AUTODRIVE="1",
               SPAGHETTIKART_TRACK=str(t), KEYS=pgo_train.keys(p), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="disk", SDL_DISKAUDIOFILE="/dev/null")
    if mode == "hash": env["GLHASH"] = "1"
    r = subprocess.run(["qemu-arm-static", "-L", PDX + "/ports/.sysroot", "-E", "LD_LIBRARY_PATH=" + PDX + "/libraries_from_pandoradx", "-E", "LD_PRELOAD=" + shim, exe], cwd=d, env=env, capture_output=True, timeout=110)
    log = r.stderr.decode(errors="replace"); pr = [l for l in log.split("\n") if re.match(r"profile: \d.*state 4", l)]
    v = lambda k: S.median(float(re.search(k + r" ([\d.]+)", l)[1]) for l in pr)
    return r.returncode, re.findall(r"GLHASH (\d+) (\w+) (\w+) (\d+) (\S+) (\d+)", log), (v("draw"), v("lists"), v("logic"), v("sound")) if pr else None
runs = [tuple(map(int, x.split(":"))) for x in sys.argv[7].split(",")]; bad = 0
sides = [(A, "a"), (A, "a2"), (B, "b")] if mode == "hash" else [(A, "a"), (B, "b")]; N = len(sides)
with cf.ThreadPoolExecutor(6 if mode == "hash" else 4) as ex: R = list(ex.map(one, [(e, g, p, t) for p, t in runs for e, g in sides]))
for i, (p, t) in enumerate(runs):
    r = R[N * i:N * i + N]; s = f"{p}P track {t:2d}: codes {' '.join(str(x[0]) for x in r)}"
    if mode == "hash":   # a few pictures around loading differ between two runs of the same build: those are left out
        h = [x[1] for x in r]; n = min(map(len, h)); noisy = [j for j in range(n) if h[0][j] != h[1][j]]; diff = [h[0][j][0] for j in range(n) if j not in noisy and (h[2][j][5] != "0" or h[0][j][2:4] != h[2][j][2:4] or abs(float(h[0][j][4]) - float(h[2][j][4])) > TOL * float(h[0][j][4]))]
        exact = sum(x == y for x, y in zip(h[0], h[2]))
        ok = all(x[0] == 0 for x in r) and len({len(x) for x in h}) == 1 and n > 1000 and len(noisy) < 40 and not diff
        s += f", {n} pictures, {len(noisy)} left out, " + (f"{exact} identical, the rest but for rounding" if ok else f"FAIL: {len(diff)} differ, first {diff[:5]}"); bad += not ok
    else:
        s += " | " + "  ".join(f"{k} {x:.1f} -> {y:.1f} ms ({100 * (y / x - 1):+.0f}%)" for k, x, y in zip(("draw", "lists", "logic", "sound"), r[0][2], r[1][2]) if x)
    print(s)
sys.exit(bad > 0)
