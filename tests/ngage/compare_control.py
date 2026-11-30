#!/usr/bin/env python3
"""Compare test_control output of the fixed-point and float builds."""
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
    if g in ("curvetime", "entered"):
        # ms: 1 ms of truncation, or the quantisation of the Real speed (0.01 -> 655/65536,
        # 0.055%) times the result; reported as a multiple of that allowance
        err = err / max(1.0, 6e-4 * abs(b))
    groups.setdefault(g, []).append(err)
tol = {"scmfloat": 0, "scmip": 0, "int2real": 0.0005,
       "curvescale": 0.002, "curvepos": 0.02, "curvedir": 0.005,
       "curvetime": 1, "entered": 1, "curveprog": 3e-5,
       "bridge": 0.0005, "crusher": 1, "recpackrx": 1, "recpacksp": 1, "recpackst": 1,
       "recunpack": 1e-4, "rndrb": 1e-3, "rndpp": 1e-3, "rndpf": 3e-5, "phone": 3e-5, "pathpos": 0.01, "pathtime": 1e-4, "pathspeed": 1e-5}
names = {"scmfloat": "script float args, every int16 (exact)", "scmip": "script ip advance",
         "int2real": "ScriptIntToReal (float saturated to Real range)",
         "curvescale": "CCurves::CalcSpeedScaleFactor (units)", "curvepos": "CCurves::CalcCurvePoint position (units)",
         "curvedir": "CCurves::CalcCurvePoint direction x curve time (units)",
         "curvetime": "curve time ms (x allowance: 1 ms or 0.06%)", "entered": "time entered curve (x allowance)",
         "curveprog": "position along curve from ms, capped", "bridge": "bridge lift height (units)",
         "crusher": "crusher reward ($)", "recpackrx": "record pack: right.x (int8)", "recpacksp": "record pack: speed (int16)",
         "recpackst": "record pack: steer (int8)", "recunpack": "record unpack", "rndrb": "road block rotation (0.003f literal: 0.2%)", "rndpp": "path random offset (units)", "rndpf": "path random fraction",
         "phone": "phone up.z", "pathpos": "plane path position (units)", "pathtime": "plane/train path time (s)", "pathspeed": "plane path speed"}
for g, errs in groups.items():
    check(f"{names.get(g, g)}: {len(errs)}", max(errs), tol.get(g, 1e-3))
missing = [k for k in fl if k != "TRAP" and k not in fx]
check("cases missing in fixed build", len(missing), 0)
check("overflow traps (fixed build)", len(fx.get("TRAP", [])), 0)
print("FAILED %d" % fails if fails else "ALL PASS")
sys.exit(1 if fails else 0)
