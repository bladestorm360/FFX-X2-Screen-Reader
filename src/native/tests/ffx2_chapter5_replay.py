"""Check Chapter 5 field navigation against an installed English FFX2_Data.vbf."""
import argparse
from collections import Counter
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ffx2_chapter2_replay import (
    NATIVE, binding_checker, bindings, instructions, read_fields, request, shows, uses_model,
)
from ffx2_chapter3_replay import earlier_locals, transfers


def require(ok, key):
    if not ok:
        raise ValueError(f"unexpected Chapter 5 data at {key}")


def existing():
    seen = earlier_locals()
    for chapter in (3, 4):
        # Chapter 4 lands separately and owns the shared Moonflow targets.
        if chapter == 4 and not (NATIVE / "ffx2_chapter4_triggers.inc").exists():
            continue
        for name, _, _, _, local, *_ in bindings("triggers", chapter):
            seen.add((name, int(local)))
        for name, _, _, first, last in bindings("chests", chapter):
            seen.update((name, i) for i in range(int(first), int(last) + 1))
        for table in ("actors", "controls"):
            seen.update((name, int(local)) for name, _, _, local, *_ in bindings(table, chapter))
    return seen


def check_crossings(events, check, rows):
    # The ordinary cloisters request a separate dispatcher. It chooses
    # the layout at runtime, so none of these exits promises a floor.
    cloisters = {"stbv1000": 16, "stbv1100": 22, "stbv1200": 24, "stbv1300": 25, "stbv1400": 31}
    rooms = {
        "ikai0900": (222,), "ikai1000": (245,), "wegn0000": (222, 246, 246),
        "wegn0100": (245,), "ptkl1900": (183,), "klyt0200": (73, 71),
        "mihn0400": (268,), "mihn0900": (37, 37), "kino1300": (196,),
        "bika0300": (284,), "bika0600": (119, 119, 305), "bika1200": (234,)*5,
        "bika1300": (234,)*4, "kami1100": (98,), "bvyt0500": (269,),
        "stbv0900": (269, 171, 270), "stbv1000": (270, 270, 171),
        "stbv1100": (271, 271, 171), "stbv1200": (270, 171, 270),
        "stbv1300": (271, 271, 171), "stbv1400": (272, 171),
        "nagi0002": (115, 105, 101), "nagi0900": (212,), "mtgz0300": (91, 143),
        "zkrn0000": (146, 95), "zkrn0200": (145, 147),
    }
    delegated = {
        ("ikai1000", 27): (19, 13), ("wegn0000", 279): (116, 10),
        ("ptkl1900", 75): (68, 7), ("mihn0900", 135): (89, 7),
    }
    handoffs = {
        ("hiku2904", 39): (18, 2), ("hiku2904", 40): (18, 10),
        ("ikai1000", 26): (19, 11), ("wegn0000", 251): (116, 8),
        ("kino1300", 56): (46, 2), ("djyt0300", 42): (34, 17),
        ("guad0000", 64): (44, 13), ("kami0300", 51): (35, 10),
        ("kami1100", 67): (38, 6), ("mcfr0300", 39): (4, 8),
        ("bika0600", 66): (51, 6), ("zkrn0100", 75): (63, 3),
        **{("wegn0100", i): (56, j) for i, j in zip((69, 71, 72, 73, 74), (3, 12, 14, 16, 17))},
        **{("wegn0000", i): (0, i-175) for i in range(301, 315)},
        **{("kino0100", i): (30, i-37 if i < 66 else 22) for i in range(61, 67)},
        **{("nagi0900", i): (i-17, 6) for i in range(40, 51)},
    }
    exits = Counter()
    for name, length, count, kind, local, label, *transfer in rows:
        local, kind = int(local), int(kind)
        key = name, local
        require(kind in (2, 3, 5, 6), key)
        ops = check(name, length, count, kind, local, 4 if kind in (2, 3) else 2)
        if kind in (2, 3) or transfer == ["true"]:
            room = rooms[name][exits[name]]
            destination = (cloisters[name], 3) if name in cloisters and room != 171 else delegated.get(key)
            if destination:
                require(request(ops, *destination), key)
                ops = instructions(events[name], *destination)
            require(transfers(ops, room), (key, room))
            exits[name] += 1
        elif key in handoffs:
            require(request(ops, *handoffs[key]), key)
        elif key == ("mihn0900", 136):
            require(shows(ops, 37), key)
        elif key == ("bika0600", 65):
            require(shows(ops, 15) and request(ops, 51, 6), key)
        elif name == "stbv0900":
            require(shows(ops, {31: 6, 32: 52}[local]), key)
        elif name == "ikai0900" and 103 <= local <= 106:
            require(request(ops, local-78, 7) and request(instructions(events[name], 14, 2), local, 4), key)
        else:
            require(any(op in (0x36, 0x38) for op, _ in ops), key)
    require(exits == {name: len(ids) for name, ids in rooms.items()}, exits)
    return sum(exits.values())


def check_controls(events, check, rows):
    keyboards = {202: (117, 17), 209: (121, 19), 217: (126, 20)}
    fragments = dict(zip((201, 206, 207, 208, 210, 211, 212), (9, 11, 12, 13, 14, 15, 16)))
    pedestals = dict(zip((176, 178, 182, 188, 192, 195, 199), range(2, 9)))
    requests = {
        ("kino1200", 25): (18, 7), ("djyt0100", 43): (21, 8), ("guad0000", 53): (3, 26),
        ("mtgz0000", 24): (21, 9), ("mtgz0100", 10): (7, 6), ("mtgz0600", 14): (13, 6),
        ("mtgz0600", 15): (13, 7), ("mtgz1000", 7): (1, 8),
        ("stbv1000", 12): (0, 11), ("stbv1100", 15): (12, 6),
        ("stbv1200", 15): (12, 6), ("stbv1300", 17): (11, 10),
        ("stbv1300", 18): (14, 6), ("stbv1400", 22): (19, 6),
        **{("stbv1200", i): (10, i-6) for i in range(16, 19)},
    }
    for name, length, count, local, entry, label in rows:
        local, entry = int(local), int(entry)
        key = name, local
        event = events[name]
        ops = check(name, length, count, 3, local, entry)
        if name == "ikai0900":
            if local < 78:
                require(entry == 5 and request(ops, 0, 72) and request(ops, 0, 73), key)
            elif local < 81:
                require(entry == 4 and request(ops, 51, local-72), key)
            else:
                require(entry == 5 and shows(ops, 28) and request(ops, 63, 6), key)
        elif name == "wegn0000":
            if local in keyboards:
                # Page 10 asks to play the keyboard. The next worker supplies
                # the required note count and the game's control legend.
                worker, page = keyboards[local]
                prompt = instructions(event, worker, 2)
                choice = [(0xae, v) for v in (0, 10, 0, 1, 256, 224, 4)] + [(0xd8, 0x13b)]
                require(entry == 2 and any(ops[i:i+8] == choice for i in range(len(ops)))
                        and request(ops, worker, 2)
                        and shows(prompt, page) and shows(prompt, 18), key)
            elif local in fragments:
                require(entry == (5 if local in (206, 207) else 4) and shows(ops, fragments[local]), key)
            elif local in pedestals:
                require(entry == 6 and shows(ops, pedestals[local]), key)
            elif local < 200:
                require(entry == 6 and any(op in (0x36, 0x38) for op, _ in ops), key)
            else:
                barriers = {200: 26, 203: 28, 204: 29, 205: 30, 213: 31, 214: 32, 215: 33, 216: 34}
                require(entry == 5 and request(ops, 0, barriers[local]), key)
        elif name == "kami1100":
            if local < 50:
                require(entry == 2 and shows(ops, 92) and shows(ops, (93, 112, 130)[local-47]), key)
            else:
                require(entry == 2 and shows(ops, 148) and request(ops, 40, 6)
                        and request(ops, local-29, 6) and label == f'L"Code wall {local-49}"', key)
        elif name == "mihn0900":
            require(entry == 2 and request(ops, 91, 8) and all(shows(ops, p) for p in range(32, 37))
                    and label == f'L"Colony wall {local-95}"', key)
        elif name == "nagi0800":
            require(local == 72 and entry == 5 and transfers(ops, 258), key)
        elif name in ("bika1200", "bika1300"):
            require(entry == 4 and request(ops, 0, 33 if name == "bika1200" else 7), key)
        else:
            require(request(ops, *requests.pop(key)), key)
    require(not requests, requests)


def check_talk(events, check, tables):
    chests = 0
    for name, length, count, first, last in tables["chests"]:
        for local in range(int(first), int(last)+1):
            talk = check(name, length, count, 1, local, 2)
            setup = 9 if name == "ikai0900" else 10 if (name, local) == ("kami1100", 15) else 0
            require(uses_model(instructions(events[name], local, setup), 0x5002)
                    and (0xd8, 0x501b) in talk and any((op, 0x15b) in talk for op in (0xd8, 0xb5)),
                    (name, local, "chest"))
            chests += 1

    actors = {}
    for name, length, count, local, model, label in tables["actors"]:
        key = name, length, count, int(local), label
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
        if (name, local) in (("ptkl1900", 7), ("guad0000", 27)):
            # Identical model, distinct performers. Check the local's own heading page.
            page, speaker = (42, 'L"Pukara"') if name == "ptkl1900" else (195, 'L"Pukutak"')
            require(shows(talk, page) and label == speaker, (name, local))
        elif name == "mihn0900":
            require(shows(talk, 30) and shows(talk, 31) and request(talk, 91, 8), (name, local))
        elif name == "kami1100":
            require(local == 16 and request(talk, 38, 8) and request(talk, 15, 8), name)
        elif name == "ikai1000":
            require(shows(talk, {11: 60, 12: 65, 13: 67}[local]), (name, local))
        elif name == "wegn0000":
            require(shows(talk, 0) and request(talk, 113, 6), name)
        elif name == "djyt0800":
            require(shows(talk, 29) and shows(talk, 3) and request(talk, 33, 8), name)
        elif name == "hiku2904":
            require(request(talk, 18, 3), name)
    return chests, len(actors)


def check_story(events, pages):
    # All five flight options lead into 221 via the destination's story
    # entry. An enabled return to 222 bypasses that earlier route.
    bridge = instructions(events["hiku2904"], 18, 5)
    require(shows(bridge, 17) and transfers(bridge, 222), "Abyss shortcut")
    for room, name, worker in ((140, "bsyt0600", 7), (80, "klyt1200", 5), (56, "djyt0900", 9),
                               (213, "stbv0500", 28), (104, "nagi0600", 7)):
        require(transfers(bridge, room) and transfers(instructions(events[name], worker, 1), 221), name)

    for name, worker, entry, page in (
        ("ikai0900", 0, 72, 22), ("wegn0000", 113, 6, 58), ("wegn0000", 162, 2, 27),
        ("wegn0000", 169, 2, 57), ("ikai1000", 23, 61, 57),
        ("wegn0100", 22, 2, 0), ("wegn0300", 24, 29, 27), ("end0100", 10, 2, 10),
        ("kino0100", 30, 23, 3), ("djyt0300", 32, 7, 0), ("djyt0800", 33, 7, 1),
        ("kami0300", 35, 11, 0), ("kami1100", 38, 1, 0), ("bika0600", 51, 6, 14),
        ("mtgz0100", 7, 6, 0), ("mtgz0600", 13, 7, 15), ("nagi0900", 36, 6, 0),
    ):
        require(shows(instructions(events[name], worker, entry), page), (name, worker, entry, page))
    for name, worker, entry, room in (
        ("wegn0100", 56, 18, 292), ("wegn0100", 56, 19, 306), ("wegn0300", 18, 6, 343),
        ("kami0300", 3, 2, 249), ("kino1200", 18, 7, 287),
        ("genk0600", 4, 4, 61), ("genk0600", 5, 4, 61), ("genk0900", 3, 4, 61),
        ("genk0900", 4, 4, 66), ("genk1300", 4, 4, 66),
    ):
        require(transfers(instructions(events[name], worker, entry), room), (name, worker, entry, room))

    # The two f013 props are requested by the ending scene itself.
    require(all(request(instructions(events["end0100"], 7, 3), i, 2) for i in (4, 5)), "ending")
    for name in ("wegn0200", "wegn0300", "end0100"):
        require(all(w["type"] not in (2, 3, 5, 6) for w in events[name]["workers"]), name)
    for name, ids in {"hiku2904": (7, 8, 18, 19), "ikai0900": (29, 30, 31),
                      "ikai1000": (1, 60, 69), "wegn0000": (1, 10), "stbv0900": (69, 76, 77)}.items():
        require(all(b"\x10\x30" in pages[name, i] for i in ids), name)
    digits = {key for key, p in pages.items() if b"\x10\x53" in p}
    require(digits == {("nagi0000", i) for i in (335, 340, 382)}, digits)
    timers = {key for key, p in pages.items() if b"\x12\xe2" in p}
    require(timers == {("mihn0400", 2), ("mihn0600", 4), ("bika0600", 14)}, timers)
    require(sum(b"\x10\x30" in p for p in pages.values()) == 627, "choice row zero")
    require(sum(b"\x0b\x40" in p for p in pages.values()) == 23, "direction artwork")


def replay(path):
    tables = {t: list(bindings(t, 5)) for t in ("triggers", "controls", "chests", "actors")}
    names = {name for table in tables.values() for name, *_ in table}
    extra = {"bsyt0600", "djyt0900", "end0100", "genk0000", "genk0100", "genk0500", "genk0600",
             "genk0900", "genk1200", "genk1300", "kami0000", "klyt1200", "mcfr0100",
             "missionsel", "nagi0400", "nagi0600", "ptkl2000", "stbv0500", "wegn0200", "wegn0300"}
    no_bank = {"bika1200", "bika1300", "genk0600", "genk0900", "genk1300", "klyt0200",
               "mtgz0300", "nagi0002", "zkrn0000", "zkrn0200"}
    events, pages = read_fields(path, names | extra, no_bank)
    check = binding_checker(events, existing(), require)
    exits = check_crossings(events, check, tables["triggers"])
    check_controls(events, check, tables["controls"])
    chests, actors = check_talk(events, check, tables)
    check_story(events, pages)
    counts = (len(names), len(events), len(pages), len(tables["triggers"]), exits, chests,
              len(tables["controls"]), actors, len(tables["actors"]))
    require(counts == (77, 97, 8506, 160, 55, 56, 145, 273, 322), counts)
    print(f"PASS Chapter 5 archive. {len(names)} bound fields, {len(events)} scripts, "
          f"{len(pages)} English records, {counts[3]} crossings ({exits} exits), "
          f"{chests} chests, {counts[6]} controls, {counts[8]} model bindings for {actors} Talk targets.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Path to FFX2_Data.vbf")
    replay(parser.parse_args().archive)
