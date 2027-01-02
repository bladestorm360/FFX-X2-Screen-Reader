"""Check the Chapter 1 navigation bindings against an installed X-2 archive."""
import argparse
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
NATIVE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(NATIVE.parents[1] / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u16, u32
from vbf import Vbf


def require(ok, source):
    if not ok:
        raise ValueError(f"unexpected Chapter 1 data at {source}")


def rows(table):
    for row in (NATIVE / f"ffx2_chapter1_{table}.inc").read_text(encoding="utf8").splitlines():
        if not row.startswith("//"):
            name, length, count, a, b, *_ = row.strip()[1:-2].split(", ")
            yield name.strip('"'), int(length), int(count), int(a), int(b)


def instructions(event, local, entry):
    worker = event["workers"][local]
    code = bytes.fromhex(event["code"])
    pc = worker["entries"][entry]
    end = min((p for w in event["workers"] for p in w["entries"] if p > pc), default=len(code))
    ops = []
    while pc < end:
        op = code[pc]
        value = u16(code, pc + 1) if op >= 128 else None
        if op == 0xad:
            op, value = 0xae, worker["ints"][value]
        ops.append((op, value))
        pc += 3 if op >= 128 else 1
    return ops


def request(ops, worker, entry):
    return any(op in (0x36, 0x38) and ops[i-2:i] == [(0xae, worker), (0xae, entry)]
               for i, (op, _) in enumerate(ops) if i >= 2)


def replay(path):
    archive = Vbf(path)
    index = {entry.name: entry for entry in archive.entries}

    def read(name):
        return archive.read(index["ffx_ps2/ffx2/master/" + name])

    triggers, chests = list(rows("triggers")), list(rows("chests"))
    extra = """lchb0100 lchb0200 lchb0300 lchb0400 lchb0900 lchb1000
               lchb1100 lchb1200 lchb1300 lchb1400""".split()
    names = {name for name, *_ in triggers + chests}.union(extra)
    events, pages = {}, {}
    for name in sorted(names):
        stem = f"{name[:2]}/{name}/{name}"
        events[name] = parse_event(read(f"jppc/event/obj/{stem}.ebp"))
        if name in ("lchb0900", "lchb1000"):  # No English message file in this release.
            continue
        bank = read(f"new_uspc/event/obj_ps3/{stem}.bin")

        def offset(i):
            packed = u32(bank, 8 * i)
            return (packed & 0xffff) | ((packed >> 4) & 0x30000)

        for i in range(offset(0) // 8):
            start = offset(i)
            pages[name, i] = bank[start:bank.index(b"\0", start)]

    def binding(name, length, count, kind, local):
        event = events[name]
        workers = event["workers"]
        require((event["script"], len(event["code"]) // 2, len(workers), workers[local]["type"])
                == (name, length, count, kind), (name, local))
        return event

    # Non-transfer callbacks must still call their specific story worker.
    handoffs = {
        ("bsil0800", 21): (16, 6), ("bsil0800", 22): (16, 7), ("bsil0800", 23): (16, 8),
        ("klyt0000", 105): (68, 28), ("zkrn0100", 74): (63, 2),
        ("dome0700", 36): (0, 10), ("dome0700", 37): (0, 11),
        ("dome0600", 20): (11, 2), ("dome0800", 12): (7, 2),
        ("kino0000", 57): (36, 4), ("kino0000", 58): (36, 4), ("kino0500", 33): (18, 2),
        ("kino0100", 50): (30, 4), ("kino1200", 26): (18, 3),
        ("djyt0000", 28): (21, 7), ("djyt0100", 49): (39, 10), ("djyt0100", 50): (39, 15),
        ("guad0000", 62): (18, 7),
        **{("klyt0100", local): (104, 9) for local in (111, 113, 115)},
    }
    for name, length, count, kind, local in triggers:
        event = binding(name, length, count, kind, local)
        ops = instructions(event, local, 2 if kind == 5 else 4)
        key = name, local
        if key in handoffs:
            require(request(ops, *handoffs[key]), key)
        elif kind == 5 and name in ("kino0100", "kino1200"):
            room, entrance = {("kino0100", 67): (196, 0), ("kino1200", 27): (43, 2)}[key]
            require(any(ops[i-2:i+1] == [(0xae, room), (0xae, entrance), (0xd8, 0x11)]
                        for i in range(2, len(ops))), key)
        elif key == ("klyt0000", 91):
            require(any(pair == (0xd8, 0x13b) and ops[i-6] == (0xae, 54)
                        for i, pair in enumerate(ops) if i >= 6), key)
        else:
            require(kind in (2, 3) and any(op == 0xd8 and v in (0x11, 0x10b)
                    and ops[i-2][0] == ops[i-1][0] == 0xae
                    for i, (op, v) in enumerate(ops) if i >= 2), key)

    total = 0
    for name, length, count, first, last in chests:
        for local in range(first, last + 1):
            event = binding(name, length, count, 1, local)
            init, talk = (instructions(event, local, j) for j in (0, 2))
            require(any(pair == (0xd8, 1) and init[i-1] == (0xae, 0x5002)
                        for i, pair in enumerate(init) if i), (name, local, "model"))
            require((0xd8, 0x501b) in talk and any((op, 0x15b) in talk for op in (0xd8, 0xb5)),
                    (name, local, "chest"))
            total += 1

    for name, local, page in (("bsil0600", 40, 61), ("bsil0400", 25, 9),
                              ("bsil0000", 31, 61), ("bsil0000", 32, 61),
                              ("djyt0200", 9, 16), ("luca0100", 48, None)):
        event = events[name]
        init, talk = (instructions(event, local, j) for j in (0, 2))
        require(event["workers"][local]["type"] == 3 and (0xd8, 0x57) in init
                and (0xd8, 0x58) in init, (name, local, "rectangle"))
        if page is None:
            require(request(talk, 36, 6) and request(talk, 33, 7), "broadcast staff")
        else:
            require((0xd8, 0x6a) in talk and any(pair == (0xd8, 0x64) and talk[i-1] == (0xae, page)
                    for i, pair in enumerate(talk) if i), (name, local, "page"))
            if name.startswith("bsil"):
                require((0xd8, 0x9e) in talk and pages[name, page].endswith(b"\x12\x30"), name)

    for name, first, messages in (("kino0000", 53, (260, 261)), ("kino0100", 45, (2, 102, 103)),
                                  ("kino0500", 26, (40, 40, 41, 41, 40, 41, 40))):
        for local, message in enumerate(messages, first):
            event = events[name]
            press, enter = (instructions(event, local, j) for j in (5, 6))
            require(event["workers"][local]["type"] == 3 and (0xb5, 0x4d) in press
                    and any(pair == (0xd8, 0x64) and enter[i-1] == (0xae, message)
                            for i, pair in enumerate(enter) if i)
                    and b"\x0b\x35" in pages[name, message], (name, local, "lift"))

    for name, local, entry, model in (
        ("bsil0200", 10, 0, 0x5057), ("bsil0800", 6, 0, 0x505f), ("bsil0800", 8, 0, 0x505e),
        ("dome0300", 5, 6, 0x2073), ("dome0700", 17, 6, 0x2073),
        ("kino0000", 3, 8, 0x20a0), ("genk0000", 3, 6, 0x20a6),
        ("genk0100", 3, 7, 0x2094), ("bika0800", 11, 6, 0x2068),
        ("genk0500", 3, 6, 0x20a6), ("genk1200", 1, 6, 0x20a6), ("bika0800", 38, 0, 0x110b),
        ("luca0100", 33, 0, 0x2072), ("luca0100", 36, 0, 0x2081),
    ):
        ops = instructions(events[name], local, entry)
        require(any(op == 0xd8 and v in (1, 0x134) and ops[i-1] == (0xae, model)
                    for i, (op, v) in enumerate(ops) if i), (name, local, "model"))

    digits = {key for key, page in pages.items() if b"\x10\x53" in page}
    require(digits == {("bsil0200", 21), ("bsil0800", 28)}, "four-digit locks")
    require(sum(b"\x10\x30" in page for page in pages.values()) == 500, "choice row zero")
    require(sum(b"\x0b\x40" in page for page in pages.values()) == 27, "direction artwork")
    for name, i, order in (("dome0600", 12, b"02341"), ("djyt0200", 16, b"012"),
                           ("klyt0100", 16, b"0123"), ("klyt0000", 8, b"0123")):
        require(b"".join(re.findall(rb"\x10(.)", pages[name, i])) == order, (name, i))
    for key in (("mcfr0200", 0), ("mcfr1300", 5), ("bika0800", 320)):
        require(re.match(rb"\x09\x30[\x30-\xff]+\x03", pages[key]), key)
    counts = (len(names), len(pages), len(triggers), total)
    require(counts == (102, 8336, 216, 79), counts)
    print(f"PASS Chapter 1 archive. {len(names)} scripts, {len(pages)} English records, "
          f"{len(triggers)} crossings, {total} chests, six Talk rectangles, 12 lift controls, 14 actor bindings.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Path to FFX2_Data.vbf")
    replay(parser.parse_args().archive)
