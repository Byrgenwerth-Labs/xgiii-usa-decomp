"""The texts that functions use, in the order of the code: texts.py NAME... | FILE.c | 0xADDRESS...

A text is found where an address of .rodata or .sdata is made (lui and addiu, or from $gp). One that stands in a table isn't listed: `draft FILE.c` prints the tables."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compare


def text_at(elf, a):
    out = b""
    while len(out) < 400:
        c = elf.read(a, 1)
        if not c or c == b"\0":
            break
        out, a = out + c, a + 1
    try:
        text = out.decode("cp932")
    except UnicodeDecodeError:
        return None
    return text if all(c.isprintable() or c in "\n\t\r" for c in text) else None


def main():
    r = compare.Retail()
    if not sys.argv[1:]:
        print(__doc__)
        return
    ranges = [(r.elf.sections[n][3], r.elf.sections[n][3] + r.elf.sections[n][5]) for n in (".rodata", ".sdata")]
    gp = r.elf.gp()
    for a in sys.argv[1:]:
        if a[:2] == "0x":
            print(a, repr(text_at(r.elf, int(a, 16))))
            continue
        for f in r.funcs:
            if f["name"] != a and not f["file"].endswith("/" + a.replace("\\", "/").split("/")[-1]):
                continue
            high, seen = {}, []
            for w, in struct.iter_unpack("<I", r.elf.read(int(f["address"], 16), int(f["size"]))):
                op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
                low = (w & 0xFFFF) - ((w & 0x8000) << 1)
                at = high[rs] + low if op == 9 and rs in high else gp + low if op == 9 and rs == 28 else 0
                if op == 15:
                    high[rt] = (w & 0xFFFF) << 16
                if any(lo <= at < hi for lo, hi in ranges) and at not in seen:
                    seen.append(at)
            texts = [(at, text_at(r.elf, at)) for at in seen]
            if any(t for _at, t in texts):
                print(f["name"])
                for at, t in texts:
                    if t:
                        print(f"  0x{at:08X}  {t!r}")


if __name__ == "__main__":
    main()
