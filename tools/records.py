#!/usr/bin/env python3
"""The variables and blocks that the debug info records, ours beside the original's: a function can match and still lack a local, a block or an inline function.

    python tools/records.py                          every function in src/: only those that differ
    python tools/records.py FILE.c [NAME ...]        one file, or some of its functions
    -a                                               the ones that agree, too

Of a pair, the records in front of the first difference are left out but for three. In optimised code a variable without a register has no record, but its block has: "{ }"."""
import os
import sys

import build
import compare
import show
import stabs

AROUND = 14                                              # how many records behind the first difference are shown


def flat(records):
    return [kind if kind in "{}" else f"{what[1]} {what[2]}" for _a, _n, kind, what in records if kind != "line"]


def folder(unit):
    """The folder that the original's compiler ran in, which the names of its headers start from"""
    return "X:/Dev/" + unit.split("/")[0] + "/"


def ours(unit, retail):
    """{function: its records} of a file's own object"""
    d = build.read(build.obj_path(unit))
    path = os.path.join(build.BUILD, f"records.{os.getpid()}.o")
    build.save(path, d[:compare.json.loads(d[d.rindex(build.MARK) + len(build.MARK):])["object"]])
    try:
        records = show.debug_records(stabs.Elf(path), folder(unit))
    finally:
        os.remove(path)
    return {name: flat(records.get(start, [])) for name, start, _size in compare.Obj(unit, retail).functions()}


def main():
    args = [a for a in sys.argv[1:] if a != "-a"]
    units = [args[0].replace("\\", "/").removeprefix("src/")] if args else build.sources()
    known = build.sources()
    units = [next((s for s in known if s.endswith("/" + u.replace("\\", "/"))), u) for u in units]      # HUD.c is enough
    unknown = [u for u in units if u not in known]
    if unknown:
        print(f"not in {build.SRC}: {unknown[0]}")
        return 2
    if not build.build(units if args else None):
        return 2
    retail = compare.Retail()
    original = show.cached_records(retail.elf, compare.retail_path())
    at = {(f["file"], f["name"]): int(f["address"], 16) for f in retail.funcs}
    same = other = 0
    for unit in units:
        for name, mine in ours(unit, retail).items():
            if args[1:] and name not in args[1:] or (unit, name) not in at:
                continue
            theirs = flat(original.get(at[unit, name], []))
            same += mine == theirs
            other += mine != theirs
            if mine == theirs and "-a" not in sys.argv:
                continue
            first = next((i for i, (a, b) in enumerate(zip(theirs, mine)) if a != b), min(len(theirs), len(mine)))
            start = 0 if mine == theirs else max(0, first - 3)
            end = None if mine == theirs else first + AROUND
            print(f"{unit} {name}" + (": the same" if mine == theirs else f": record {first + 1} of {len(theirs)}, ours has {len(mine)}"))
            for who, r in (("original", theirs), ("ours", mine))[:1 if mine == theirs else 2]:
                print(f"  {who + ':':9s} {'... ' * (start > 0)}{'; '.join(r[start:end])}")
    print(f"{same} of {same + other} functions with the same records")
    return 0


if __name__ == "__main__":
    sys.exit(main())
