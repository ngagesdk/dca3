#!/usr/bin/env python3
"""Compare test_physics output: fixed-point build vs float build.
Speeds in units/frame (and rad/frame), impulses and masses in kg.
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
    print(f'{name:52s} {value:10.4g}  tol {tol:<8g} {"ok" if ok else "FAIL"}')

def speeds(tag, tol_move, tol_turn, label):
    em = et = 0
    for i, a in fx[tag].items():
        b = fl[tag][i]
        em = max(em, max(abs(a[k] - b[k]) for k in range(3)))
        et = max(et, max(abs(a[k] - b[k]) for k in range(3, 6)))
    report(f'{label}: move speed diff (u/frame)', em, tol_move)
    report(f'{label}: turn speed diff (rad/frame)', et, tol_turn)

# An impulse is (speed difference) x mass: one Q16.16 step of speed on a
# 25 t vehicle is 0.4 kg*u/frame, so small impulses are judged absolutely.
# The speeds that result are compared separately and are what matters.
def impulses(tag, label):
    mis = 0; worst = 0
    for i, a in fx[tag].items():
        b = fl[tag][i]
        if a[0] != b[0]: mis += 1; continue
        if a[0]:
            for k in (1, 2):
                worst = max(worst, abs(a[k] - b[k]) / (0.002 * abs(b[k]) + 6.0))
    report(f'{label}: hit flag differs', mis, 0)
    report(f'{label}: impulse diff / (0.2% + 6 kg*u/frame)', worst, 1)

impulses('VV', 'vehicle/vehicle')
speeds('VA', 2e-3, 2e-4, 'vehicle/vehicle A')
speeds('VB', 2e-3, 2e-4, 'vehicle/vehicle B')
impulses('PV', 'ped/vehicle')
speeds('PA', 2e-3, 2e-4, 'ped/vehicle A')
speeds('PB', 2e-3, 2e-4, 'ped/vehicle B')
speeds('TF', 2e-4, 2e-4, 'ApplyMoveForce + ApplyTurnForce')
rel = 0
for i, a in fx['GM'].items():
    b = fl['GM'][i]
    rel = max(rel, abs(a[0] - b[0]) / b[0], abs(a[1] - b[1]) / b[1])
report('effective mass (GetMass/Tweak) relative diff', rel, 2e-3)
speeds('FR', 2e-3, 5e-4, 'friction, 50 frames')
# 200 frames of v *= f: f itself is only known to half a Q16.16 step
# (~0.3% of the damping after 200 frames), drag = k*v^2/2 is ~80 steps, and
# a turn speed below ~50 steps stops shrinking under *0.99 (rounding).
speeds('AR', 5e-3, 1e-3, 'air resistance, 200 frames')
speeds('SP', 2e-3, 2e-4, 'springs, 100 frames')
print('ALL PASS' if not fails else f'FAILED {fails}')
sys.exit(1 if fails else 0)
