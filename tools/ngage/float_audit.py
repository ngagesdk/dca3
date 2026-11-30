#!/usr/bin/env python3
"""Track floating-point usage while porting GTA III to the N-Gage.

  float_audit.py report [root...]   per-directory / top-file counts (markdown)
  float_audit.py strict [root...]   exit 1 if any float/double token remains
                                    (lines tagged `fx-literal-only` are allowed:
                                    compile-time literal conversion only)
Comments and string literals are stripped before counting.
"""
import os, re, sys
from collections import Counter

SRC_EXT = (".cpp", ".c", ".h", ".hpp", ".inl")
TOK_TYPE = re.compile(r"\b(float|double|long\s+double)\b")
TOK_LIT = re.compile(r"(?<![\w.])\d+\.\d*(?:[eE][-+]?\d+)?f?\b|(?<![\w.])\.\d+(?:[eE][-+]?\d+)?f?\b")
TOK_FN = re.compile(r"\b(sinf?|cosf?|tanf?|sqrtf?|powf?|atan2f?|atanf?|asinf?|acosf?|fabsf?|floorf?|ceilf?|expf?|logf?|fmodf?|__builtin_\w+f)\s*\(")

def strip(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    text = re.sub(r"//[^\n]*", lambda m: " fx-literal-only" if "fx-literal-only" in m.group(0) else "", text)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    return text

def scan(path):
    with open(path, encoding="latin-1") as f:
        lines = strip(f.read()).split("\n")
    types = lits = fns = 0
    hits = []
    for n, line in enumerate(lines, 1):
        if "fx-literal-only" in line:
            continue
        t = len(TOK_TYPE.findall(line)); types += t
        lits += len(TOK_LIT.findall(line)); fns += len(TOK_FN.findall(line))
        if t: hits.append((n, line.strip()))
    return types, lits, fns, hits

def walk(roots):
    for root in roots:
        for d, _, files in os.walk(root):
            for fn in files:
                if fn.endswith(SRC_EXT):
                    yield os.path.join(d, fn)

def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "report"
    roots = sys.argv[2:] or (["src/ngage"] if mode == "strict" else ["src/liberty"])
    if mode == "strict":
        bad = 0
        for p in walk(roots):
            for n, line in scan(p)[3]:
                print(f"{p}:{n}: {line}"); bad += 1
        print(f"strict: {bad} float/double token line(s)")
        return 1 if bad else 0
    per_dir, per_file = Counter(), []
    tot = Counter()
    for p in walk(roots):
        t, l, f, _ = scan(p)
        top = os.path.relpath(p, roots[0]).split(os.sep)[0]
        per_dir[top] += t
        tot["types"] += t; tot["literals"] += l; tot["mathcalls"] += f; tot["files"] += 1 if t else 0
        per_file.append((t, l, f, p))
    print(f"# Float audit: {', '.join(roots)}\n")
    print(f"float/double tokens **{tot['types']}**, float literals {tot['literals']}, "
          f"libm calls {tot['mathcalls']}, files with floats {tot['files']}\n")
    print("| directory | float/double tokens |\n|---|---|")
    for d, c in per_dir.most_common():
        print(f"| {d} | {c} |")
    print("\n| top files | tokens | literals | libm |\n|---|---|---|---|")
    for t, l, f, p in sorted(per_file, reverse=True)[:25]:
        print(f"| {p} | {t} | {l} | {f} |")
    return 0

if __name__ == "__main__":
    sys.exit(main())
