#!/usr/bin/env python3
"""Compare test_vehicle output: fixed-point build vs float build.
HD = converted handling (turn mass kg, engine accel u/frame^2, max/cruise
velocity u/frame, brake decel, buoyancy kg), GR = gear table,
AC = full-throttle run (forward speed, side speed, gear), CO/BR = speed and
distance after coasting / braking, TU = 12 frames of cornering.
Exit status 1 on failure."""
import sys
from collections import defaultdict

def load(path):
    d = defaultdict(dict)
    for line in open(path):
        f = line.split()
        d[f[0]][int(f[1])] = [float(x) for x in f[2:]]
    return d

fx, fl = load(sys.argv[1]), load(sys.argv[2])
fails = 0
def report(name, value, tol):
    global fails
    ok = value <= tol
    fails += not ok
    print(f'{name:58s} {value:10.4g}  tol {tol:<8g} {"ok" if ok else "FAIL"}')

def rel(a, b, floor): return abs(a - b) / max(abs(b), floor)

e = max(rel(a[k], fl['HD'][i][k], 1e-6) for i, a in fx['HD'].items() for k in (0, 1, 2, 3))
report('handling: turn mass, engine accel, max/cruise speed (rel)', e, 1e-3)
e = max(rel(a[k], fl['HD'][i][k], 1e-6) for i, a in fx['HD'].items() for k in (4, 5))
report('handling: brake decel, buoyancy (rel, ~70 Q16 steps)', e, 3e-3)
e = max(abs(a[k] - fl['GR'][i][k]) for i, a in fx['GR'].items() for k in range(3))
report('gear table speeds (u/frame)', e, 2e-4)

# Per-frame drive and friction increments are 20-300 steps of Q16.16 (heavy
# vehicles at 50 fps the fewest), so speeds and distances drift a few
# per cent over hundreds of frames; the time step 2.5 (N-Gage) runs drift less.
e = 0; gears = 0
for i, a in fx['AC'].items():
    b = fl['AC'][i]
    e = max(e, abs(a[0] - b[0]) / max(abs(b[0]), 0.1))
    gears = max(gears, abs(a[2] - b[2]))
# grip-limited launches: the per-wheel adhesion is ~100 Q16.16 steps, so the
# fixed build gains ~1% more speed per frame; shift points then move by a frame
report('full throttle: forward speed (rel to max(v, 0.1))', e, 0.05)
report('full throttle: gear difference', gears, 1)
for tag, label in (('CO', 'after coasting'), ('BR', 'after braking')):
    ev = max(abs(a[0] - fl[tag][i][0]) / 0.36 for i, a in fx[tag].items())    # vs a typical top speed
    ed = max(rel(a[1], fl[tag][i][1], 10) for i, a in fx[tag].items())
    report(f'{label}: speed diff / 0.36 u/frame', ev, 0.03)
    report(f'{label}: distance (rel)', ed, 0.03)
e = max(abs(a[k] - fl['TU'][i][k]) for i, a in fx['TU'].items() for k in range(3))
report('cornering, 12 frames: move/turn speed diff', e, 1.5e-3)
e = max(abs(a[k] - fl['TU'][i][k]) for i, a in fx['TU'].items() for k in (3, 4))
report('cornering, 12 frames: position diff (units)', e, 0.03)
print('ALL PASS' if not fails else f'FAILED {fails}')
sys.exit(1 if fails else 0)
