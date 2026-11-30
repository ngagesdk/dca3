#!/usr/bin/env python3
"""Compare test_collision output: fixed-point build vs float build (and the
double reference printed by both). Exit status 1 on failure."""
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
def report(name, value, tol, fmt='%.3g'):
    global fails
    ok = value <= tol
    fails += not ok
    print(f'{name:46s} {fmt % value:>10s}  tol {tol:<8g} {"ok" if ok else "FAIL"}')

# line/sphere: hit flags may only differ in near-tangent / near-endpoint cases
mis = big = 0; terr = 0
for i, a in fx['LS'].items():
    b = fl['LS'][i]
    hitF, phitF, tF, refhit, tref, margin = a[0], a[1], a[2], a[3], a[4], a[5]
    if (a[0] != b[0] or a[1] != b[1]) and margin > 1e-3: mis += 1
    if phitF and b[1]: terr = max(terr, abs(tF - b[2]))
report('line/sphere: hit differs (margin > 1e-3)', mis, 0)
report('line/sphere: |t fixed - t float|', terr, 2e-4)

mis = 0; terr = perr = 0
for i, a in fx['LB'].items():
    b = fl['LB'][i]
    if a[0] != b[0] or a[1] != b[1]: mis += 1
    if a[1] and b[1]:
        terr = max(terr, abs(a[2] - b[2])); perr = max(perr, max(abs(a[k] - b[k]) for k in (3, 4, 5)))
report('line/box: hit differs', mis, 3)
report('line/box: |t| diff', terr, 2e-4)
report('line/box: hit point diff (units)', perr, 0.05)

# line/triangle and sphere/triangle: the compressed plane (normal in 1/4096,
# dist in 1/128) dominates the error in BOTH builds and the two builds
# quantise it differently, so judge each against the exact reference.
worse = 0; efx = efl = 0; n = 0
for i, a in fx['LT'].items():
    b = fl['LT'][i]
    edge, endd, refhit = a[5], a[6], a[3]
    if edge > 0.05 and endd > 0.05 and a[1] != refhit and b[1] == refhit: worse += 1
    if a[1] and b[1] and refhit:
        n += 1
        len_ = endd / max(1e-9, min(abs(a[4]), abs(a[4] - 1)))     # line length
        efx = max(efx, abs(a[2] - a[4]) * len_); efl = max(efl, abs(b[2] - a[4]) * len_)
report('line/triangle: fixed wrong where float right', worse, 0)
report('line/triangle: max hit error, fixed (units)', efx, max(0.05, 1.5 * efl))
print(f'{"   (float build, same measure)":46s} {efl:10.3g}')
report('line/triangle: cases hit (sanity, >300)', 0 if n > 300 else 1, 0)

worse = 0; efx = efl = 0; n = 0
for i, a in fx['ST'].items():
    b = fl['ST'][i]
    ref, r = a[4], a[5]
    refhit = ref < r
    if abs(ref - r) > 0.05 and a[1] != refhit and b[1] == refhit: worse += 1
    if a[1] and b[1]:
        n += 1
        efx = max(efx, abs(a[3] - ref)); efl = max(efl, abs(b[3] - ref))
report('sphere/triangle: fixed wrong where float right', worse, 0)
report('sphere/triangle: max distance error, fixed', efx, max(0.05, 1.5 * efl))
print(f'{"   (float build, same measure)":46s} {efl:10.3g}')
report('sphere/triangle: cases hit (sanity, >200)', 0 if n > 200 else 1, 0)

err = 0
for i, a in fx['DL'].items():
    b = fl['DL'][i]
    err = max(err, abs(a[0] - a[2]), abs(a[1] - a[2]))
report('DistToLine, world coords: |fixed - double|', err, 0.02)

mis = 0; derr = 0
for i, a in fx['SS'].items():
    b = fl['SS'][i]
    if a[0] != b[0] or a[1] != b[1] or a[3] != b[3]: mis += 1
    if a[1] and b[1]: derr = max(derr, abs(a[2] - b[2]))
    if a[3] and b[3]: derr = max(derr, abs(a[4] - b[4]))
report('sphere/sphere+box: hit differs', mis, 1)
report('sphere/sphere+box: depth diff', derr, 5e-3)   # box-centre side choice can flip at dist ~0

print('ALL PASS' if not fails else f'FAILED {fails}')
sys.exit(1 if fails else 0)
