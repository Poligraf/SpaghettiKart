#!/usr/bin/env python3
"""Plays every track with one and two players (PC build), and the battle and versus modes, and writes the shader programs they need to pandory_shaders.inc.
usage: shader_list.py <Spaghettify, PC test build> <shim-host.so> <data folder> <work folder> <pandory_shaders.inc>"""
import concurrent.futures as cf, os, re, shutil, subprocess, sys
sys.dont_write_bytecode = True; exe, shim, data, work, out = map(os.path.abspath, sys.argv[1:6]); LAST = int(os.environ.get("LAST", 12000))   # whole races, and on to the next track
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.argv[1:5] = [exe, shim, data, work]
import pgo_train
pgo_train.END = LAST
tap = pgo_train.tap
def mode(down):   # two players, then "down" times down in the list of games: versus is 1, battle 2
    k = tap(300, 30) + tap(420, 79) + tap(500, 4)
    for i in range(down): k += tap(600 + 60 * i, 81)
    for f in range(800, 2000, 70): k += tap(f, 4) + tap(f + 20, 14)
    for f in range(2300, LAST - 60, 150): k += tap(f, 7) + tap(f + 70, 17)
    return ";".join("%d:%d:%s" % x for x in sorted(k))
def on(keys): return keys + "".join(";%d:4:d;%d:4:u" % (f, f + 6) for f in range(5000, LAST - 100, 160))   # the results' "next"
RUNS = [(f"{p}p-{t}", on(pgo_train.keys(p)), {"SPAGHETTIKART_TRACK": str(t)}) for p in (1, 2) for t in range(16)] + [("versus", on(mode(1)), {}), ("battle", on(mode(2)), {})]
def one(r):
    name, keys, more = r; d = os.path.join(work, "sh-" + name); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in ("mk64.o2r", "spaghetti.o2r"): os.symlink(os.path.join(data, f), os.path.join(d, f))
    env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_WINDOW="1", SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_AUTODRIVE="1", SPAGHETTIKART_PROFILE="1", SPAGHETTIKART_WARM="0",
               SPAGHETTIKART_STATE="1", KEYS=keys, LAST=str(LAST), SHOTS="3000", SHOTDIR=".", SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", LD_PRELOAD=shim, **more)
    rc = subprocess.run([exe], cwd=d, env=env, stdout=subprocess.DEVNULL, stderr=open(os.path.join(d, "out.log"), "wb"), timeout=100).returncode
    log = open(os.path.join(d, "out.log"), errors="replace").read(); return name, rc, re.findall(r"^program: \{ (0x\w+ull), (0x\w+ull) \}", log, re.M), len(re.findall(r"profile: \d.*state 4", log))
with cf.ThreadPoolExecutor(int(os.environ.get("JOBS", 5))) as ex: res = list(ex.map(one, RUNS))
seen = {}
for name, rc, ids, races in res:
    new = [i for i in dict.fromkeys(ids) if i not in seen]
    for i in ids: seen[i] = seen.get(i, 0) + 1
    print(f"{name}: code {rc}, {races} race readings, {len(ids)} programs, {len(new)} not seen before")
order = sorted(seen, key=lambda i: -seen[i])   # the ones most races need come first
open(out, "w").write("// { shader_id0, shader_id1 }, made by tests/shader_list.py\n" + "".join("{ %s, %s },\n" % i for i in order))
print(len(order), "programs"); sys.exit(any(rc for _, rc, _, _ in res))
