#!/usr/bin/env python3
"""Compare test_peds output of the fixed-point and float builds."""
import sys
def load(p):
    d = {}
    for line in open(p):
        parts = line.split()
        if parts[0] == "TRAP":
            d.setdefault("TRAP", []).append(line.strip()); continue
        d[" ".join(parts[:-1])] = parts[-1]
    return d
fx, fl = load(sys.argv[1]), load(sys.argv[2])
fails = 0
def check(name, err, tol):
    global fails
    ok = err <= tol
    fails += not ok
    print(f"{name:<52} {err:10.3g}  tol {tol:<8g} {'ok' if ok else 'FAIL'}")
groups = {}
for k, v in fl.items():
    if k == "TRAP" or k not in fx: continue
    g = k.split()[0]
    a, b = float(fx[k]), float(v)
    groups.setdefault(g, []).append(abs(a - b))
# speed changes: absolute u/frame (2 Q16.16 steps = 3e-5); shake in Hz-like units;
# ms values exact to 1 ms; timer ratio to 1e-4; its <= 0 branch must match exactly
tol = {"dvped": 3e-5, "punch": 3e-5, "dvcar": 3e-5, "dvobj": 3e-5, "shake": 0.6, "massratio": 1e-4,
       "ms280": 1, "ms1000": 1, "ratio": 1e-4, "ratiobranch": 0}
names = {"dvped": "ped impulses: speed change (u/frame)", "punch": "punch on ped: speed change (u/frame)",
         "dvcar": "car impulses 0.8-25 t: speed change (u/frame)", "dvobj": "object impulses: speed change (u/frame)",
         "shake": "car shake frequency", "massratio": "Min(mass/1400 kg, 1)", "ms280": "280*dist*interval -> ms",
         "ms1000": "anim length * 1000 -> ms", "ratio": "(timer-now)/600, capped", "ratiobranch": "timer <= 0 branch"}
for g, errs in groups.items():
    check(f"{names.get(g, g)}: {len(errs)}", max(errs), tol.get(g, 1e-3))
missing = [k for k in fl if k != "TRAP" and k not in fx]
check("cases missing in fixed build", len(missing), 0)
check("overflow traps (fixed build)", len(fx.get("TRAP", [])), 0)
print("FAILED %d" % fails if fails else "ALL PASS")
sys.exit(1 if fails else 0)
