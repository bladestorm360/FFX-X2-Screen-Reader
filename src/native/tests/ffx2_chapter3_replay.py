"""Replay the Chapter 3 field bindings against an installed English FFX2_Data.vbf."""
import argparse
from collections import Counter
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ffx2_chapter2_replay import (
    binding_checker, bindings, instructions, read_fields, request, shows, uses_model,
)


def require(ok, key):
    if not ok:
        raise ValueError(f"unexpected Chapter 3 data at {key}")


def transfers(ops, room):
    return any(op == 0xd8 and v in (0x11, 0x10b) and ops[i-2] == (0xae, room)
               and ops[i-1][0] == 0xae for i, (op, v) in enumerate(ops) if i >= 2)


def earlier_locals():
    seen = set()
    for chapter in (1, 2):
        seen.update((name, int(local)) for name, _, _, _, local, *_ in bindings("triggers", chapter))
        seen.update((name, local) for name, _, _, first, last in bindings("chests", chapter)
                    for local in range(int(first), int(last) + 1))
    for table in ("controls", "actors"):
        seen.update((name, int(local)) for name, _, _, local, *_ in bindings(table))
    return seen


def check_crossings(events, check, rows):
    # Destination calls in table order. Some exits also support other story states.
    rooms = {
        "bsyt0000": (136,), "bsyt0100": (135, 139), "bsyt0500": (136, 140), "bsyt0600": (139,),
        "klyt0000": (71,), "klyt0300": (74, 75, 76), "klyt0500": (73, 77), "klyt1600": (73, 309),
        "klyt0600": (73,), "klyt0700": (73,), "klyt0900": (78, 74), "klyt1700": (78, 308),
        "klyt1500": (79, 77), "klyt1000": (310, 309), "klyt1100": (77, 80), "klyt1800": (78, 80),
        "klyt1200": (310,), "djyt0300": (53, 55), "djyt0600": (50, 55), "djyt0700": (56, 53),
        "djyt0800": (56, 53), "djyt0900": (55,),
        "lchb0000_u": (294, 161, 158, 165, 164), "lchb1800_u": (295, 156, 162),
        "luca0100_u": (296, 294), "luca0600_u": (295, 33), "mihn0000": (169, 241),
        "mcfr1400": (100,), "bika0300": (234,), "bika0700": (234,)*7, "bika0900": (234,)*4,
        "bika1000": (234,)*2, "bika1100": (234,)*7, "bika1400": (234,)*3, "nagi0600": (103,),
        "mtgz0001": (101, 226, 229), "mtgz0101": (225, 227), "mtgz0201": (226, 228),
        "mtgz1301": (227, 229, 218, 218, 218, 179), "mtgz0601": (228, 230, 230, 230, 231),
        "mtgz0701": (229,)*3, "mtgz1001": (229, 232), "mtgz1101": (231, 145), "stbv0200": (171,),
    }
    # The Kilika doors request a separate worker which makes the transfer.
    doors = {
        ("klyt0300", 60): (57, 6), ("klyt0300", 61): (57, 7),
        ("klyt0500", 21): (19, 6), ("klyt1600", 15): (13, 6),
        ("klyt0900", 28): (25, 6), ("klyt1700", 27): (24, 6),
        ("klyt1100", 22): (20, 6), ("klyt1800", 21): (19, 6),
    }
    handoffs = {
        ("bsyt0000", 26): (1, 6), ("bsyt0100", 53): (48, 9), ("bsyt0100", 54): (48, 7),
        ("bsyt0500", 26): (21, 6), ("klyt0000", 112): (0, 46), ("guad0600", 26): (0, 36),
        ("guad0800", 69): (47, 30), ("nagi0500", 42): (26, 6), ("nagi0000", 167): (125, 6),
        ("mtgz1001", 19): (14, 6), ("zkrn0100", 73): (3, 8),
        **{("klyt1500", i): (0, i-9) for i in range(33, 36)},
        **{("djyt0600", i): (0, j) for i, j in enumerate((13, 14, 11, 12), 50)},
        **{("maca0000", i): (27, j) for i, j in enumerate((2, 5, 6), 38)},
        **{("mtgz0001", i): (19, 6 if i < 28 else 10) for i in range(26, 30)},
        **{("mtgz0101", i): (21, 6) for i in (28, 29)},
    }
    pages = {
        ("ptkl2100", 102): (4, 9, 11), ("klyt0000", 111): (73, 74), ("nagi0700", 13): (7,),
        ("stbv0200", 48): (46, 51), ("stbv0200", 49): (82, 87), ("stbv0200", 50): (105, 110),
        ("mtgz1101", 10): (0,),
    }
    exits = Counter()
    for name, length, count, kind, local, label, *transfer in rows:
        local, kind = int(local), int(kind)
        key = name, local
        require(kind in (2, 3, 5, 6), key)
        ops = check(name, length, count, kind, local, 4 if kind in (2, 3) else 2)
        if kind in (2, 3) or transfer == ["true"]:
            if key in doors:
                require(request(ops, *doors[key]), key)
                ops = instructions(events[name], *doors[key])
            room = rooms[name][exits[name]]
            require(transfers(ops, room), (key, room))
            exits[name] += 1
        elif key in handoffs:
            require(request(ops, *handoffs[key]), key)
        elif key in pages:
            require(all(shows(ops, p) for p in pages[key]), key)
        elif label.startswith('L"Machina encounter'):
            # A possible post-battle return to the agency is not a travel command.
            require(kind == 6 and transfers(ops, 37) and (0xd8, 0x4005) in ops, key)
        else:
            require(any(op in (0x36, 0x38) for op, _ in ops), key)
    require(exits == {name: len(ids) for name, ids in rooms.items()}, exits)
    return sum(exits.values())


def check_controls(events, check, rows):
    cactus = dict(zip((40, *range(41, 62, 2)),
                      (112, 132, 144, 152, 160, 168, 174, 184, 192, 199, 207, 215)))
    for name, length, count, local, entry, label in rows:
        local, entry = int(local), int(entry)
        key = name, local
        event = events[name]
        ops = check(name, length, count, 3, local, entry)
        if name == "djyt0600" and local >= 43:
            # Five distinct Talk boxes. Their coordinates identify the locals, not the solution.
            x, z = ((30, 117), (27, 151), (0, 162), (-27, 151), (-30, 117))[local-43]
            setup = instructions(event, local, 8)
            position = [(0xae, x & 65535), (0xae, -67 & 65535), (0xae, z), (0xd8, 0x57)]
            require(entry == 2 and request(ops, 20, 8) and request(ops, 35, 7)
                    and setup[:4] == position and label == f'L"Altar {local-42}"', key)
        elif name == "djyt0600":
            page = {41: 32, 42: 31}[local]
            require(entry == 5 and (0xb5, 0x4d) in ops and request(ops, 0, local-25)
                    and shows(instructions(event, local, 6), page), key)
        elif name in ("klyt0900", "klyt1700", "klyt0000", "bika0300"):
            # These use crossing 4 for the prompt and inside 5 for the action.
            action = instructions(event, local, 5)
            require(entry == 4 and (0xb5, 0x4c) in action, key)
            if name == "bika0300":
                require(shows(ops, 111) and shows(action, cactus[local]), key)
            elif name == "klyt0000":
                require(shows(ops, 76) and request(action, 0, 45), key)
            else:
                down = label == 'L"Lift down"'
                require(shows(ops, 10 if down else 11) and
                        request(action, 25 if name == "klyt0900" else 24, 7 if down else 8), key)
        elif name == "klyt1500":
            destination = {26: (11, 20), 30: (11, 31)}.get(local, (20, 6))
            require(entry == 4 and request(ops, *destination), key)
        elif name == "nagi0400":
            require(entry == 4 and request(ops, 18, 8) and (0xb5, 0x13b) in ops, key)
        elif name.startswith("mtgz"):
            page = 29 if name == "mtgz0101" else 6
            require(entry == 4 and shows(ops, page) and shows(ops, page+1), key)
        else:
            require(name.startswith("bika") and entry == 4 and request(ops, 0, 33 if name == "bika0800" else 7)
                    and (0xd8, 0x64) in ops, key)


def check_talk(events, check, tables):
    chests = 0
    for name, length, count, first, last in tables["chests"]:
        for local in range(int(first), int(last)+1):
            talk = check(name, length, count, 1, local, 2)
            require(uses_model(instructions(events[name], local, 0), 0x5002)
                    and (0xd8, 0x501b) in talk and any((op, 0x15b) in talk for op in (0xd8, 0xb5)),
                    (name, local, "chest"))
            chests += 1

    # Challenge rooms distinguish the m107 locals. Outside the Nation, the
    # passage chest and the chocobo also lead to challenges in certain states.
    challenges = {
        ("bika0000", 28): 297, ("bsil0000", 21): 298, ("ptkl2100", 69): 299,
        ("guad0800", 43): 300, ("nagi0100", 1): 301, ("kami0300", 32): 302,
        ("mtgz0201", 4): 303, ("ptkl2000", 5): 304,
        **{("bika0300", i): room for i, room in
           enumerate((297, 298, 299, 303, 301, 301, 305, 302, 300, 304), 19)},
    }

    # Some workers select between models at setup. Each key must be distinct
    # and the same fallback must be appropriate for both forms.
    actors = {}
    for name, length, count, local, model, label in tables["actors"]:
        local = int(local)
        key = name, length, count, local, label
        models = actors.setdefault(key, set())
        require(model not in models, (key, model))
        models.add(model)
    for (name, length, count, local, label), models in actors.items():
        talk = check(name, length, count, 1, local, 2)
        event = events[name]
        for model in models:
            value = "cmnawf".index(model[1]) * 0x1000 + int(model[2:-1])
            require(any(uses_model(instructions(event, local, j), value)
                        for j in range(len(event["workers"][local]["entries"]))), (name, local, model))
        if name == "nagi0500":
            handoff = (8, 9, 10, 10, 10, 11, 12, 13, 14, 14, 15, 15, 16, 17, 18)[local-1]
            require(request(talk, 26, handoff) and label == f'L"Tourist {local}"', local)
        if label.startswith('L"Sphere Break'):
            require(transfers(talk, 189), (name, local))
        if (name, local) in challenges:
            require(transfers(talk, challenges.pop((name, local))), (name, local, "challenge"))
        if name.startswith('mihn') and all(m[1] == 'm' for m in models):
            require((0xd8, 0x15b) in talk, (name, local))
    require(not challenges, challenges)
    return chests, len(actors)


def replay(path):
    tables = {t: list(bindings(t, 3)) for t in ("triggers", "controls", "chests", "actors")}
    names = {name for table in tables.values() for name, *_ in table}
    events, pages = read_fields(path, names | {"missionsel"}, {"djyt0700"})
    check = binding_checker(events, earlier_locals(), require)
    exits = check_crossings(events, check, tables["triggers"])
    check_controls(events, check, tables["controls"])
    chests, actors = check_talk(events, check, tables)

    for name, worker, entry, page in (
        ("bsyt0000", 11, 2, 61), ("klyt1500", 7, 2, 16), ("nagi0400", 24, 17, 15),
        ("guad0600", 19, 41, 39),
        ("bsyt0100", 48, 9, 1), ("bsyt0500", 21, 6, 0), ("klyt0300", 53, 1, 0),
        ("djyt0600", 8, 2, 16), ("mtgz1001", 14, 6, 0), ("maca0000", 27, 3, 0),
        ("mihn0600", 37, 1, 0), ("nagi0500", 34, 5, 64), ("guad0800", 8, 12, 3),
    ):
        require(shows(instructions(events[name], worker, entry), page), (name, worker, entry, page))
    for i in (22, 23):
        require(b"".join(re.findall(rb"\x10(.)", pages["djyt0600", i])) == bytes(range(0x30, 0x4b)),
                ("Djose password", i))
    digits = {key for key, p in pages.items() if b"\x10\x53" in p}
    require(digits == {("nagi0000", i) for i in (335, 340, 382)}, digits)
    require(sum(b"\x10\x30" in p for p in pages.values()) == 534, "choice row zero")
    require(sum(b"\x0b\x40" in p for p in pages.values()) == 28, "direction artwork")
    timers = {key for key, p in pages.items() if b"\x12\xe2" in p}
    require(timers == {("mihn0400", 2), ("mihn0500", 2), ("mihn0600", 4)}, timers)
    counts = len(names), len(pages), len(tables["triggers"]), exits, chests, len(tables["controls"]), actors
    require(counts == (88, 8409, 173, 104, 18, 58, 216) and len(tables["actors"]) == 221, counts)
    print(f"PASS Chapter 3 archive. {len(names)} fields plus Mission Select, {len(pages)} English records, "
          f"{counts[2]} crossings ({exits} exits), {chests} chests, {counts[5]} controls, "
          f"{len(tables['actors'])} model bindings for {actors} Talk targets.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Path to FFX2_Data.vbf")
    replay(parser.parse_args().archive)
