#!/usr/bin/env python3
"""The game is asked to stop (SIGTERM, as the box's front end or devlink does) at different moments: it must end by itself with code 0.
usage: stop_test.py <Spaghettify, PC test build> <shim-host.so> <data folder> <work folder> [rounds]"""
import concurrent.futures as cf, os, shutil, signal, subprocess, sys, time
sys.dont_write_bytecode = True; exe, shim, data, work = map(os.path.abspath, sys.argv[1:5]); rounds = int(sys.argv[5]) if len(sys.argv) > 5 else 20
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.argv[1:5] = [exe, shim, data, work]
import pgo_train
pgo_train.END = 90000
def one(i):
    d = os.path.join(work, f"stop-{i}"); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in ("mk64.o2r", "spaghetti.o2r"): os.symlink(os.path.join(data, f), os.path.join(d, f))
    env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_WINDOW="1", SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_PROFILE="1", SPAGHETTIKART_AUTODRIVE="1", KEYS=pgo_train.keys(1 + i % 2),
               SPAGHETTIKART_TRACK=str(i % 16), SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", LD_PRELOAD=shim)
    with open(os.path.join(d, "out.log"), "wb") as o:
        p = subprocess.Popen([exe], cwd=d, env=env, stdout=o, stderr=o); time.sleep(0.6 + 0.35 * i); racing = b"state 4" in open(os.path.join(d, "out.log"), "rb").read()
        p.send_signal(signal.SIGTERM); t = time.time()
        try: rc = p.wait(8)
        except subprocess.TimeoutExpired: p.kill(); p.wait(); rc = "hangs"
    return rc == 0, f"{'ok  ' if rc == 0 else 'FAIL'} stopped {'in a race' if racing else 'before a race'}: code {rc} after {time.time() - t:.2f} s"
with cf.ThreadPoolExecutor(5) as ex: res = list(ex.map(one, range(rounds)))
print("\n".join(r[1] for r in res)); print("STOP", "OK" if all(r[0] for r in res) else "FAILED"); sys.exit(not all(r[0] for r in res))
