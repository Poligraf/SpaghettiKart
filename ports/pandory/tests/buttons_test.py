#!/usr/bin/env python3
"""Every cabinet button in the real game (PC test build): scripted key events in, the game's own state out.
usage: buttons_test.py <Spaghettify> <shim-host.so> <folder with mk64.o2r and spaghetti.o2r> <work folder> [race|quit1|quit2|all]"""
import os, re, shutil, subprocess, sys, concurrent.futures as cf
exe, shim, data, work = map(os.path.abspath, sys.argv[1:5]); what = sys.argv[5] if len(sys.argv) > 5 else "all"
A, B, C, D, E, F, S1, S2, N, SEL, SEL2, UP, DOWN, LEFT, RIGHT = 4, 5, 6, 7, 8, 9, 30, 31, 17, 12, 38, 82, 81, 80, 79
fails = []
def ok(c, msg):
    print(("  ok   " if c else "  FAIL ") + msg)
    if not c: fails.append(msg)
def run(name, keys, last):
    d = os.path.join(work, name); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in ("mk64.o2r", "spaghetti.o2r"): os.symlink(os.path.join(data, f), os.path.join(d, f))
    env = dict(os.environ, SHIP_HOME=".", SPAGHETTIKART_WINDOW="1", SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", LD_PRELOAD=shim,
               SPAGHETTIKART_PACE="0", SPAGHETTIKART_FRAMESKIP="0", SPAGHETTIKART_STATE="1", LAST=str(last),
               KEYS=";".join(f"{f}:{k}:{e}" for f, k, e in keys))
    p = subprocess.run([exe], cwd=d, env=env, capture_output=True, text=True, errors="replace", timeout=100)
    open(os.path.join(d, "out.log"), "w").write(p.stderr)
    st = [dict((k, v) for k, v in (x.split("=") for x in l.split()[1:])) for l in p.stderr.split("\n") if re.match(r"STATE f=\d+ .*hud=-?\d+$", l)]
    return p.returncode, States(st, last), p.stderr
class States(list):
    """indexed by the shim's frame (it counts input polls, about three a game frame)"""
    def __init__(self, rows, last):
        self.rows = rows; by = []; j = 0
        for f in range(last + 1):
            while j < len(rows) - 1 and int(rows[j]["p"]) < f: j += 1
            by.append(rows[j])
        super().__init__(by if rows else [])
def tap(f, k, n=6): return [(f, k, "d"), (f + n, k, "u")]
def menus():
    k = tap(120, S1)
    for f in range(260, 1300, 70): k += tap(f, A)
    return k
I = lambda s, k: int(s[k]); FL = lambda s, k: float(s[k]); H = lambda s, k: int(s[k], 16)
def at(st, a, b): return st[a:b]

def race():
    k = menus()
    # (frames are counted by the shim; the race's green light comes at about 1800)
    k += [(1500, A, "d"), (2050, A, "u")] + [(2060, B, "d"), (2130, B, "u")]
    k += [(2140, A, "d")] + tap(2200, LEFT, 20) + tap(2240, RIGHT, 20) + tap(2300, C, 8) + tap(2340, D) + tap(2380, E) + tap(2420, F)
    for i, b in enumerate((K for K in (14, 15, 16, 17, 18, 19, SEL, SEL2, S2))): k += tap(2460 + 12 * i, b, 6)   # must do nothing here
    k += tap(2600, S1) + [(2690, DOWN, "d"), (2696, DOWN, "u")] + tap(2720, UP) + tap(2760, S1) + [(2850, A, "u")]
    rc, st, log = run("race", k, 2900)
    print("race:"); ok(rc == 0 and len(st) > 2800 and int(st.rows[-1]['p']) > 2800, f"ran to the end (code {rc}, {len(st)} frames)")
    if len(st) < 2800: return
    base = lambda a, b, key: [I(s, key) for s in at(st, a, b)]
    def held(bit, a, b): return any(H(s, "btn") & bit for s in at(st, a, b))
    ok(I(st[2000], "gs") == 4, "button 1 goes through every menu to a race")
    v = max(FL(s, "speed") for s in at(st, 1850, 2050)); ok(v > 2, f"button 1 accelerates (speed {v:.2f})")
    a, b = FL(st[2062], "speed"), FL(st[2128], "speed"); ok(held(0x4000, 2062, 2125) and b < a * 0.5, f"button 2 brakes ({a:.2f} to {b:.2f})")
    ok(min(base(2202, 2222, "sx")) < -40 and max(base(2242, 2262, "sx")) > 40, "left and right steer")
    r = [I(s, "rot") for s in at(st, 2198, 2265)]; ok(len(set(r)) > 5, "the kart turns")
    y0 = FL(st[2298], "y"); hop = max(FL(s, "y") for s in at(st, 2300, 2318)) - y0
    ok(held(0x10, 2300, 2310) and hop > 0.5, f"button 3 hops ({hop:.1f} up)")
    ok(held(0x2000, 2340, 2347), "button 4 reaches the game as the item button")
    ok(I(st[2378], "zoom") != I(st[2392], "zoom"), "button 5 changes the camera")
    ok(I(st[2418], "hud") != I(st[2432], "hud"), "button 6 changes the map display")
    ok(not any(H(s, "btn") & ~0x8000 for s in at(st, 2462, 2580)), "player 2's buttons, both Selects and Start 2 do nothing")
    ok(I(st[2598], "pause") == 0 and I(st[2640], "pause") != 0, "Start pauses")
    ok(min(base(2690, 2700, "sy")) < -40 and max(base(2720, 2730, "sy")) > 40, "up and down reach the pause menu")
    ok(I(st[2800], "pause") == 0, "Start goes on")

def title():
    rc, st, log = run("title", tap(300, S1), 700)
    print("title:"); ok(rc == 0 and I(st[295], "menu") == 10 and I(st[690], "menu") == 11, f"Start opens the menu from the title (menu {st[295]['menu']} to {st[690]['menu']})")

def item():
    k = menus() + [(1500, A, "d")]
    for f in range(2300, 9000, 240): k += tap(f, LEFT, 30) + tap(f + 120, RIGHT, 20)
    rc, st, log = run("item_find", k, 3400)
    print("item:")
    got = next((i for i, s in enumerate(st) if i > 1900 and I(s, "item") != 0), None)
    ok(got is not None, f"an item box gives an item (frame {got})")
    if got is None: return
    press = got + 20
    rc, st, log = run("item_use", k + tap(press, D), press + 60)
    before = I(st[press - 3], "item"); after = [I(s, "item") for s in at(st, press + 1, press + 50)]
    ok(before != 0 and any(x != before for x in after), f"button 4 uses it (item {before} to {after[-1] if after else '?'})")

def quit_(name, a, b, text):
    rc, st, log = run(name, menus() + [(1500, A, "d"), (2000, A, "u"), (2100, a, "d"), (2110, b, "d")], 2400)
    print(name + ":"); ok(rc == 0 and "shim: last frame" not in log and st and 2100 < int(st.rows[-1]['p']) < 2250, f"{text} leaves the game (code {rc}, at {st.rows[-1]['p'] if st else '?'})")

jobs = {"title": title, "race": race, "item": item, "quit1": lambda: quit_("quit1", S1, D, "Start + button 4"), "quit2": lambda: quit_("quit2", S2, N, "player 2's Start + button 4")}
for n, f in jobs.items():
    if what in (n, "all"): f()
print("BUTTONS", "FAILED: " + "; ".join(fails) if fails else "OK"); sys.exit(bool(fails))
