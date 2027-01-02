"""Check the experimental Chapter 2 bindings against an installed FFX2_Data.vbf."""
import argparse
from collections import Counter
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ffx2_chapter1_replay import NATIVE, Vbf, instructions, parse_event, request, rows, u32


def require(condition, key):
    if not condition:
        raise ValueError(f"unexpected Chapter 2 data at {key}")


def bindings(table, chapter=2):
    path = NATIVE / f"ffx2_chapter{chapter}_{table}.inc"
    for line in path.read_text(encoding="utf8").splitlines():
        if line.startswith("//"):
            continue
        name, length, count, *fields = line.strip()[1:-2].split(", ")
        yield name.strip('"'), int(length), int(count), *fields


def uses_model(ops, model):
    return any(op == 0xd8 and value in (1, 0x134) and ops[i-1] == (0xae, model)
               for i, (op, value) in enumerate(ops) if i)


def shows(ops, page):
    return any(pair == (0xd8, 0x64) and ops[i-1] == (0xae, page)
               for i, pair in enumerate(ops) if i)


def read_fields(path, names, no_bank):
    archive = Vbf(path)
    index = {entry.name: entry for entry in archive.entries}

    def read(name):
        return archive.read(index["ffx_ps2/ffx2/master/" + name])

    events, pages = {}, {}
    for name in sorted(names):
        stem = f"{name[:2]}/{name}/{name}"
        events[name] = parse_event(read(f"jppc/event/obj/{stem}.ebp"))
        if name in no_bank:
            continue  # No English message bank.
        bank = read(f"new_uspc/event/obj_ps3/{stem}.bin")

        def offset(i):
            packed = u32(bank, 8 * i)
            return (packed & 0xffff) | ((packed >> 4) & 0x30000)

        for i in range(offset(0) // 8):
            start = offset(i)
            pages[name, i] = bank[start:bank.index(b"\0", start)]

    return events, pages


def binding_checker(events, seen, require):
    def check(name, length, count, kind, local, entry):
        event = events[name]
        key = name, local
        require(key not in seen, (key, "duplicate"))
        seen.add(key)
        workers = event["workers"]
        require((event["script"], len(event["code"]) // 2, len(workers), workers[local]["type"])
                == (name, length, count, kind), key)
        ops = instructions(event, local, entry)
        require(len(ops) > 1, (key, entry))
        if kind in (3, 6):
            setup = [op for j in range(len(workers[local]["entries"]))
                     for op in instructions(event, local, j)]
            require((0xd8, 0x57) in setup and any((0xd8, call) in setup for call in (0x58, 0x59)),
                    (key, "rectangle"))
        return ops

    return check


def replay(path):
    tables = {key: list(bindings(key)) for key in ("triggers", "controls", "chests", "actors")}
    names = {name for table in tables.values() for name, *_ in table}
    no_bank = {"lchb0900", "lchb1000", "mtgz0700", "mtgz1100", "mtgz1600"}
    events, pages = read_fields(path, names, no_bank)
    seen = {(name, local) for name, _, _, _, local in rows("triggers")}
    seen.update((name, local) for name, _, _, first, last in rows("chests")
                for local in range(first, last + 1))

    check = binding_checker(events, seen, require)

    # Expected Chapter 2 room per exit, in local order. A script may also
    # contain a return to a different room in a later story state.
    rooms = {
        "kino1000": (209,)*3, "kino1100": (44,)*3, "bika0800": (234,)*5,
        "mtgz0000": (101, 90), "mtgz0100": (89, 91), "mtgz0200": (90, 217),
        "mtgz1300": (91, 143, 218, 218, 218, 179), "mtgz1600": (217,)*3,
        "mtgz0600": (217, 93, 93, 93, 94), "mtgz0700": (143,)*3,
        "mtgz1000": (143, 95), "mtgz1100": (94, 145), "mtgz1200": (217,),
        "mtgz1400": (179, 210, 210, 179, 210, 179, 210), "mtgz1500": (207,),
        "mtgz1700": (179, 208), "guad0000": (86,), "guad0500": (87, 81, 88),
        "guad0600": (86, 224), "guad0700": (86,), "guad0800": (87,),
        "bvyt0500": (172,), "bvyt1100": (171, 215, 173), "bvyt1200": (174, 172),
        "bvyt1300": (173, 197, 197), "stbv0300": (214, 174, 214, 205),
        "stbv0400": (214, 215, 197, 213), "stbv0600": (205, 197, 197, 213),
        "stbv0700": (213, 205, 172), "stbv0500": (215,),
        "bsil0501": (121, 123), "ptkl2100": (70,)*3, "lchb0000": (161, 165, 164),
        "lchb0100": (158, 156), "lchb0200": (159,), "lchb0300": (158, 161),
        "lchb0400": (161, 159), "lchb0500": (159, 156), "lchb0900": (166, 154),
        "lchb1000": (154, 162), "lchb1100": (162, 155, 155), "lchb1200": (154,),
        "lchb1300": (156,), "lchb1400": (156,), "mihn0101": (36, 37, 41),
        "mihn0600": (42,), "genk0000": (58,), "nagi0000": (115, 105, 101),
        "nagi0100": (100, 89, 102), "nagi0400": (101, 103), "nagi0500": (102,),
        "nagi0700": (100, 212), "nagi0800": (105,), "dome0000": (145,),
    }
    handoffs = {
        ("hiku3000", 51): (0, 20), ("hiku3500", 52): (0, 20),
        ("kino0000", 61): (36, 7), ("kino0400", 39): (24, 4), ("kino0400", 40): (24, 5),
        ("bika0000", 47): (38, 7), ("mtgz1300", 47): (33, 23), ("mtgz1300", 49): (33, 9),
        ("guad0600", 25): (19, 34), ("guad0700", 18): (15, 3),
        ("guad0800", 64): (47, 23), ("guad0800", 71): (47, 26),
        ("mihn0800", 62): (46, 7), ("nagi0800", 73): (61, 9),
        **{("stbv0300", local): (0, entry)
           for local, entry in enumerate((11, 19, 12, 20, 13, 21, 14, 22, 15, 23, 16, 24, 17, 18), 45)},
        **{("stbv0400", local): (0, entry)
           for local, entry in enumerate([*range(9, 14), *range(15, 20), *range(15, 42)], 34)},
    }
    exits = Counter()
    for name, length, count, kind, local, label, *transfer in tables["triggers"]:
        kind, local = int(kind), int(local)
        key = name, local
        ops = check(name, length, count, kind, local, 4 if kind in (2, 3) else 2)
        if kind in (2, 3) or transfer == ["true"]:
            room = rooms[name][exits[name]]
            require(any(op == 0xd8 and v in (0x11, 0x10b) and ops[i-2] == (0xae, room)
                        and ops[i-1][0] == 0xae for i, (op, v) in enumerate(ops) if i >= 2),
                    (key, room))
            exits[name] += 1
        elif key in handoffs:
            require(request(ops, *handoffs[key]), key)
        elif name == "stbv0300" and 69 <= local <= 74:
            blue = local % 2 == 1
            require(request(ops, 35, 2 if blue else 3) and label.startswith('L"Blue' if blue else 'L"Red')
                    and all(shows(ops, page) == blue for page in (15, 16, 17)), key)
        elif name == "mtgz1300" and local in (56, 57):
            require(shows(ops, 2), key)
        else:
            require(any(op in (0x36, 0x38) for op, _ in ops), (key, "event request"))
    require(exits == {name: len(ids) for name, ids in rooms.items()}, exits)

    switches = {
        ("guad0600", 22): (18, 2), ("guad0800", 55): (47, 9), ("guad0800", 56): (47, 32),
        ("guad0800", 57): (47, 14), ("guad0800", 58): (47, 15), ("guad0800", 59): (47, 16),
        ("guad0800", 60): (47, 17), ("guad0800", 61): (47, 35), ("bvyt1100", 23): (20, 23),
        ("stbv0600", 16): (5, 8), ("stbv0600", 17): (5, 8),
    }
    for name, length, count, local, entry, label in tables["controls"]:
        local, entry = int(local), int(entry)
        key = name, local
        ops = check(name, length, count, 3, local, entry)
        if key in switches:
            require(request(ops, *switches[key]), key)
        elif name == "nagi0500":
            enter = instructions(events[name], local, 6)
            require(entry == 5 and (0xb5, 0x4d) in ops and (0xd8, 0x64) in enter, key)
        elif name in ("kami0000", "kami0300"):
            page = 79 if name == "kami0000" else 101 if local == 47 else 73
            require(entry == (4 if page == 101 else 2) and shows(ops, page), key)
        else:
            require(entry == 2 and any(op in (0x36, 0x38) for op, _ in ops), key)

    total = 0
    for name, length, count, first, last in tables["chests"]:
        for local in range(int(first), int(last) + 1):
            talk = check(name, length, count, 1, local, 2)
            init = instructions(events[name], local, 9 if (name, local) == ("nagi0800", 54) else 0)
            require(uses_model(init, 0x5002) and (0xd8, 0x501b) in talk
                    and any((op, 0x15b) in talk for op in (0xd8, 0xb5)), (name, local, "chest"))
            total += 1

    for name, length, count, local, model, label in tables["actors"]:
        local = int(local)
        check(name, length, count, 1, local, 2)
        value = "cmnawf".index(model[1]) * 0x1000 + int(model[2:-1])
        event = events[name]
        require(any(uses_model(instructions(event, local, j), value)
                    for j in range(len(event["workers"][local]["entries"]))), (name, local, model))
        if label.startswith('L"Traveler'):
            require(len(instructions(event, local, 3)) > 1, (name, local, "alternate action"))

    digits = {key for key, page in pages.items() if b"\x10\x53" in page}
    require(digits == {("nagi0000", i) for i in (335, 340, 382)}, "numeric input")
    require(sum(b"\x10\x30" in page for page in pages.values()) == 671, "choice row zero")
    counts = (len(names), len(pages), len(tables["triggers"]), total, len(tables["controls"]), len(tables["actors"]))
    require(counts == (86, 7576, 243, 47, 35, 161), counts)
    print(f"PASS Chapter 2 archive. {counts[0]} scripts, {counts[1]} English records, "
          f"{counts[2]} crossings ({sum(exits.values())} exits), {total} chests, "
          f"{counts[4]} controls, {counts[5]} actor bindings.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Path to FFX2_Data.vbf")
    replay(parser.parse_args().archive)
