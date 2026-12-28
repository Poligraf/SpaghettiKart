#!/usr/bin/env python3
"""Two PC builds play the same races side by side and every picture of the second is compared with the first one's.
usage: pictures_test.py <build A> <its spaghetti.o2r> <build B> <its spaghetti.o2r> <shim-host.so> <folder with mk64.o2r> <work folder> [players:track,...]
SIZE=1280x720: that window size. ENVB="NAME=value": a switch for the second build only; FROM=n: compare from picture n on (600: the race). A picture fails with more than 10 pixels off by
more than 3 of 255 (the rounding of two builds moves single pixels at edges).
With one build twice, ENVB=SPAGHETTIKART_TRI_CACHE=0 and FROM=1 the menus are compared too (two players: no balloons).
Picture 251 is left out always: it is shown while the race loads and differs between two runs of one build. Pictures before the race are left out: the build number and the random balloons differ between two runs of one build."""
import concurrent.futures as cf, os, re, shutil, subprocess, sys
sys.dont_write_bytecode = True
A, oA, B, oB, shim, data, work = map(os.path.abspath, sys.argv[1:8]); FROM = int(os.environ.get("FROM", 600)); LAST = 3100
RUNS = [tuple(map(int, x.split(":"))) for x in sys.argv[8].split(",")] if len(sys.argv) > 8 else [(p, t) for p in (1, 2) for t in range(16)]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.argv[1:5] = [A, shim, data, work]
import pgo_train
pgo_train.END = LAST
def one(r):
    p, t = r; fifo = os.path.join(work, f"fifo-{p}-{t}"); os.makedirs(work, exist_ok=True)
    if os.path.exists(fifo): os.remove(fifo)
    os.mkfifo(fifo); procs = []
    for tag, exe, o2r, var in (("a", A, oA, "PICOUT"), ("b", B, oB, "PICIN")):
        d = os.path.join(work, f"pic-{tag}-{p}p-{t}"); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
        os.symlink(os.path.join(data, "mk64.o2r"), os.path.join(d, "mk64.o2r")); os.symlink(o2r, os.path.join(d, "spaghetti.o2r"))
        if os.environ.get("SIZE"):   # 1280x720 and so on; 640x480 otherwise
            w, h = map(int, os.environ["SIZE"].split("x")); open(os.path.join(d, "spaghettify.cfg.json"), "w").write('{"Window": {"Width": %d, "Height": %d, "Backend": {"Id": 2, "Name": "OpenGL"}, "Fullscreen": {"Enabled": false}}}' % (w, h))
        env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_WINDOW="1", SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_AUTODRIVE="1", SPAGHETTIKART_TRACK=str(t),
                   KEYS=pgo_train.keys(p), LAST=str(LAST), PICHASH="1", SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", LD_PRELOAD=shim, **{var: fifo})
        if tag == "b" and os.environ.get("ENVB"): env.update([os.environ["ENVB"].split("=", 1)])
        procs.append((d, subprocess.Popen([exe], cwd=d, env=env, stdout=subprocess.DEVNULL, stderr=open(os.path.join(d, "out.log"), "wb"))))
    try: rc = [q.wait(100) for _, q in procs]
    except subprocess.TimeoutExpired: [q.kill() for _, q in procs]; rc = ["timeout"]
    os.remove(fifo); log = open(os.path.join(procs[1][0], "out.log"), errors="replace").read()
    c = [tuple(map(int, x)) for x in re.findall(r"^CMP (\d+) (\d+) (\d+)$", log, re.M) if int(x[0]) >= FROM]
    bad = [x for x in c if x[2] > 30 and x[0] != 251]; ok = rc == [0, 0] and len(c) > 300 and not bad
    print("ok  " if ok else "FAIL", f"{p} player(s) track {t:2d}: codes {rc}, {len(c)} pictures, {sum(x[1] == 0 for x in c)} identical, largest difference {max((x[1] for x in c), default=-1)} of 255"
          + (f", {len(bad)} pictures with visible differences, first {bad[0][0]}, up to {max(x[2] for x in bad)} values" if bad else ""), flush=True)
    return ok
with cf.ThreadPoolExecutor(int(os.environ.get("JOBS", 4))) as ex: res = list(ex.map(one, RUNS))
print("PICTURES", "OK" if all(res) else "FAILED"); sys.exit(not all(res))
