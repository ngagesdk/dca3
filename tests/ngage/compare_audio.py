#!/usr/bin/env python3
"""Compare test_audio output of the fixed-point and float builds."""
import sys
def load(p):
    d = {}
    for line in open(p):
        parts = line.split()
        if not parts: continue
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
    print(f"{name:<56} {err:10.3g}  tol {tol:<8g} {'ok' if ok else 'FAIL'}")
groups = {}
for k, v in fl.items():
    if k == "TRAP" or k not in fx: continue
    g = k.split()[0]
    a, b = float(fx[k]), float(v)
    err = abs(a - b)
    if g == "dist2":
        err = err / max(abs(b), 1.0)
    groups.setdefault(g, []).append(err)
tol = {"freq": 2, "doppler": 2, "refl": 1, "vol": 1, "pan": 1, "dist2": 1e-5, "inrange": 0}
names = {"freq": "frequencies (Hz)", "doppler": "doppler frequency (Hz)", "refl": "reflection delay",
         "vol": "volume falloff (0-127)", "pan": "pan index", "dist2": "listener distance^2 (relative)",
         "inrange": "in-range tests up to 250 units (exact)"}
for g, errs in groups.items():
    check(f"{names.get(g, g)}: {len(errs)}", max(errs), tol.get(g, 1e-3))
missing = [k for k in fl if k != "TRAP" and k not in fx]
check("cases missing in fixed build", len(missing), 0)
check("overflow traps (fixed build)", len(fx.get("TRAP", [])), 0)
print("FAILED %d" % fails if fails else "ALL PASS")
sys.exit(1 if fails else 0)
