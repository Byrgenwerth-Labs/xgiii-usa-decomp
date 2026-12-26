"""XGRA's version of a function, to start from: xgra.py NAME...   (-p: the prototype's as well; -a: the prototype's with its asserts, whose texts name conditions and constants)

This is optional: nothing else needs it. XGRA is the studio's next game with the same libraries. Two of its releases have decompilations of their own: the American one of August 2003,
https://github.com/lemiur/xgra-usa-decomp, optimised like this game, and a prototype of September 2002, https://github.com/lemiur/xgra-prototype-decomp, unoptimised and with asserts.
Both are younger than this game, so neither is its source: what is taken over must match here, and a comment must be
true here. HH_XGRA and HH_XGRA_PROTOTYPE name the folders of their clones; the defaults are xgra-usa-decomp and
xgra-prototype-decomp next to this project."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BANNER = re.compile(r"^/\*\n=+\n([^\n]*)\n(?:[^\n]*\n)*?=+\n(?:[^\n]*\n)*?\*/\n", re.M)


def project(variable, name):
    """The src/ of one of the two projects, or None"""
    for folder in (os.environ.get(variable), os.path.join(os.path.dirname(ROOT), name)):
        if folder and os.path.isdir(os.path.join(folder, "src")):
            return os.path.join(folder, "src")
    return None


def without_asserts(text):
    out, i = [], 0
    for m in re.finditer(r"^[ \t]*UASSERT(?:TEXT)?\(", text, re.M):
        if m.start() < i:
            continue
        depth, k, quote = 0, m.end() - 1, None
        while True:                                          # to the bracket that closes it
            c = text[k]
            if quote:
                if c == "\\":
                    k += 1
                elif c == quote:
                    quote = None
            elif c in "\"'":
                quote = c
            elif c in "()":
                depth += 1 if c == "(" else -1
                if not depth:
                    break
            k += 1
        out.append(text[i:m.start()])
        i = text.index("\n", k) + 1
    return re.sub(r"\n\n\n+", "\n\n", re.sub(r"\{\n\n+", "{\n", "".join(out) + text[i:]))


def functions(text):
    """[(name, its banner and code)]"""
    found = list(BANNER.finditer(text))
    out = []
    for a, b in zip(found, found[1:] + [None]):
        body = text[a.start():b.start() if b else len(text)]
        end = re.search(r"^\}[^\n]*\n", body, re.M)
        out.append((a[1].strip(), body[:end.end()] if end else body))
    return out


def show(src, title, want, change):
    """Print the functions of `want` that this project has -> their names"""
    seen = set()
    for top, _dirs, files in os.walk(src):
        for name in sorted(files):
            with open(os.path.join(top, name), encoding="utf-8") as f:
                text = f.read()
            for n, code in functions(change(text)):
                if n in want:
                    seen.add(n)
                    print(f"// {title}: {os.path.relpath(os.path.join(top, name), src)}".replace("\\", "/"))
                    print(code)
    return seen


def main():
    want = [a for a in sys.argv[1:] if a not in ("-a", "-p")]
    if not want:
        print(__doc__)
        return
    usa, older = project("HH_XGRA", "xgra-usa-decomp"), project("HH_XGRA_PROTOTYPE", "xgra-prototype-decomp")
    seen = show(usa, "XGRA (USA)", want, lambda text: text) if usa else set()
    if older:                                                # what the American release hasn't got comes from the prototype without being asked for
        both = "-p" in sys.argv or "-a" in sys.argv
        seen |= show(older, "XGRA's prototype", want if both else [n for n in want if n not in seen], (lambda text: text) if "-a" in sys.argv else without_asserts)
    for n in want:
        if n not in seen:
            print(f"// {n}: " + ("neither project has it" if usa and older else "not found, and a project of XGRA is missing"))


if __name__ == "__main__":
    main()
