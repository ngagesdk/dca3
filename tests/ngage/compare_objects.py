#!/usr/bin/env python3
"""Compare test_objects output of the fixed-point and float builds."""
import sys
def load(p):
    d, traps = {}, []
    for line in open(p):
        parts = line.split()
        if parts[0] == "TRAP": traps.append(line.strip()); continue
        d[" ".join(parts[:-1])] = float(parts[-1])
    return d, traps
(fx, traps), (fl, _) = load(sys.argv[1]), load(sys.argv[2])
fails = 0
def check(name, err, tol):
    global fails
    ok = err <= tol; fails += not ok
    print(f"{name:<54} {err:10.3g}  tol {tol:<8g} {'ok' if ok else 'FAIL'}")
# per group: (description, tolerance, relative?)
spec = {
 "objmass":     ("object.dat mass -> units -> kg (capped 32000)", 0.01, False),
 "immovable":   ("immovable test (>= 99998 kg)", 0, False),
 "explode":     ("explosion knock-back speed change (rel)", 0.002, True),
 "boatres":     ("boat water resistance (rel)", 0.002, True),
 "boatmagic":   ("boat 'magic' resistance factor (rel)", 0.002, True),
 # a turn rate stored in Q16.16 is off by up to half a step (7.6e-6); the factor's
 # slope (up to ~15 here) turns that into ~1.2e-4
 "boatturn":    ("boat turn factor 1/(1000x^2+1)", 1.5e-4, False),
 "boatspeedup": ("boat |v|^2*delta/2500", 0.003, False),
 "audiopower":  ("collision sound power in kg (rel, <=2000 u)", 0.001, True),
 "audioquiet":  ("collision sound 'too quiet' branch", 0, False),
 "weaponkick":  ("weapon knock-back on ped (u/frame)", 3e-5, False),
 "angle":       ("debris angle from one random number (rel)", 1e-6, True),
}
groups = {}
for k, b in fl.items():
    if k not in fx: continue
    g = k.split()[0]; a = fx[k]
    desc, tol, rel = spec[g]
    if g == "objmass" and b > 32000: b = 32000.0
    if g == "audiopower" and b >= 32000: b = 32000.0      # the N-Gage cap
    err = abs(a - b) / max(abs(b), 1e-6) if rel else abs(a - b)
    if g == "audiopower" and b > 0 and b < 32000 and a == 32000.0: err = 0   # capped on purpose (>= 2000 units)
    groups.setdefault(g, []).append(err)
for g, errs in groups.items():
    desc, tol, rel = spec[g]
    check(f"{desc}: {len(errs)}", max(errs), tol)
check("cases missing in fixed build", len([k for k in fl if k not in fx]), 0)
check("overflow traps (fixed build)", len(traps), 0)
print("FAILED %d" % fails if fails else "ALL PASS")
sys.exit(1 if fails else 0)
