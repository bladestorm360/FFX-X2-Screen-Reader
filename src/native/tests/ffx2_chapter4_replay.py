"""Replay Chapter 4 field and CommSphere bindings against an installed English FFX2_Data.vbf."""
import argparse
from pathlib import Path
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ffx2_chapter2_replay import (
    binding_checker, bindings, instructions, read_fields, request, shows, uses_model,
)
from ffx2_chapter3_replay import earlier_locals, transfers


# Network room, script, worker and entry with a return to the selector.
CONNECTIONS = (
    (127, "bsvr0000", 42, 1), (180, "ptkl1900", 68, 1), (244, "ptkl2000", 14, 1),
    (73, "klyt0300", 53, 1), (183, "ptkl2100", 81, 1), (282, "lucaiwa0102", 56, 7),
    (35, "mihn0200", 45, 1), (44, "kino1000", 51, 1), (247, "suka0000", 11, 1),
    (50, "djyt0300", 32, 1), (58, "genk0100", 45, 1), (81, "guad0000", 44, 1),
    (96, "kami0000", 59, 1), (106, "mcfr0000", 23, 1), (141, "maca0000", 27, 1),
    (234, "bika0800", 57, 1), (116, "bika0000", 38, 1), (119, "bika0300", 35, 1),
    (170, "stbv0100", 37, 1), (100, "nagi0000", 142, 1), (212, "nagi0800", 61, 1),
    (225, "mtgz0001", 19, 1), (228, "mtgz1301", 70, 1), (145, "zkrn0100", 63, 1),
)

# Luca sends the player to one of four broadcasts from inside the feed.
BROADCASTS = (
    (267, "lucaiwa0602", 22, 10), (275, "lchbiwa0002", 28, 6),
    (278, "lchbiwa0302", 16, 6), (281, "lchbiwa1802", 35, 10),
)

# Room, script, return, switch and camera workers, then switch, camera and list pages.
INVESTIGATION = (
    (33, "mihn0000", 43, 47, 46, 3, 17, 31), (35, "mihn0200", 45, 47, 46, 9, 15, 28),
    (37, "mihn0400", 60, 67, 66, 1, 8, 22), (38, "mihn0500", 22, 27, 25, 0, 8, 22),
    (39, "mihn0600", 37, 42, 41, 2, 8, 22),
)


def require(ok, key):
    if not ok:
        raise ValueError(f"unexpected Chapter 4 data at {key}")


def previous_bindings():
    seen = earlier_locals()
    for table in ("actors", "controls", "triggers"):
        for name, _, _, *row in bindings(table, 3):
            seen.add((name, int(row[1 if table == "triggers" else 0])))
    for name, _, _, first, last in bindings("chests", 3):
        seen.update((name, i) for i in range(int(first), int(last) + 1))
    return seen


def check_crossings(events, check, rows):
    exits = {
        ("genk0600", 4): 61, ("genk0600", 5): 61, ("genk0900", 3): 61,
        ("genk0900", 4): 66, ("genk1300", 4): 66,
        ("kami0000", 76): 248, ("kami1000", 17): 96,
    }
    handoffs = {
        ("hiku2800", 41): (33, 13), ("hiku3200", 41): (33, 13),
        ("hiku3100", 50): (36, 4), ("genk0000", 48): (29, 2),
        **{("genk0000", i): (27, i-33) for i in range(49, 54)},
        ("genk1500", 12): (5, 7), ("genk1600", 31): (22, 8), ("kami1000", 18): (12, 6),
    }
    for name, first in (("hiku2903", 45), ("hiku3400", 46)):
        handoffs.update({(name, first): (24, 3), (name, first+1): (24, 5),
                         (name, first+2): (10, 7), (name, first+3): (24, 10)})
    for name, first in (("hiku3000", 48), ("hiku3500", 49)):
        handoffs[name, first] = handoffs[name, first+1] = (26, 6)
    for name, length, count, kind, local, label in rows:
        kind, local = int(kind), int(local)
        key = name, local
        event = events[name]
        if key in exits:
            require(kind == 2 and transfers(check(name, length, count, kind, local, 4), exits[key]), key)
        else:
            require(kind == (6 if key == ("kami1000", 18) else 5), key)
            ops = check(name, length, count, kind, local, 2)
            require(request(ops, *handoffs[key]), key)
            if label == 'L"Rehearsal instructions"':
                require(all(shows(ops, page) for page in (171, 172, 173)), key)
            if label == 'L"Hypello checkpoint"':
                require(request(ops, 11, 7) and all(shows(ops, p) for p in range(250, 254)), key)
        if kind != 6:
            # Pursuit lines get their geometry from entry 3 rather than init.
            setup = 3 if name in ("genk0000", "genk1500", "genk1600") else 0
            require((0xd8, 0x54) in instructions(event, local, setup), (key, "line"))
    require(len(rows) == len(exits) + len(handoffs), "crossings")
    for name, worker, locals_ in (("genk0000", 27, range(48, 54)), ("genk1500", 5, (12,)),
                                  ("genk1600", 22, (31,))):
        setup = instructions(events[name], worker, 1)
        require(all(request(setup, local, 3) for local in locals_), (name, "pursuit setup"))
    return len(exits)


def check_actors(events, check, rows):
    # The bridge assigns a Talk callback with channel zero and opcode 79.
    # A model alone does not establish which entry is active.
    actors = {}
    for name, length, count, local, model, label, *override in rows:
        local = int(local)
        key = name, length, count, local
        entry = int(override[0]) if override else 2
        models = actors.setdefault(key, {}).setdefault(entry, set())
        require(model not in models, (key, entry, "duplicate"))
        models.add(model)
    for (name, length, count, local), entries in actors.items():
        event = events[name]
        check(name, length, count, 1, local, next(iter(entries)))
        bodies = [instructions(event, local, j) for j in range(len(event["workers"][local]["entries"]))]
        for entry, models in entries.items():
            key = name, local, entry
            require(len(bodies[entry]) > 1, key)
            if entry != 2:
                require(name in ("hiku2903", "hiku3400"), key)
                install = [(0xae, 0), (0xae, entry), (0x79, None)]
                require(any(ops[i:i+3] == install for ops in bodies for i in range(len(ops)-2)), key)
            for model in models:
                value = "cmnawf".index(model[1]) * 0x1000 + int(model[2:-1])
                require(any(uses_model(ops, value) for ops in bodies), (key, model))
    return len(actors), sum(map(len, actors.values()))


def check_plains(events, check, tables):
    for name, length, count, local, entry, label in tables["controls"]:
        require((name, local, entry) == ("kami0300", "46", "4"), label)
        ops = check(name, length, count, 3, int(local), int(entry))
        require(request(ops, 33, 10) and request(ops, 38, 24)
                and shows(instructions(events[name], 38, 24), 24), label)
    chests = 0
    for name, length, count, first, last in tables["chests"]:
        for local in range(int(first), int(last)+1):
            talk = check(name, length, count, 1, local, 2)
            require(uses_model(instructions(events[name], local, 0), 0x5002)
                    and (0xd8, 0x501b) in talk and (0xd8, 0x15b) in talk, (name, local))
            chests += 1
    fight = instructions(events["kami1000"], 12, 6)
    require((0xd8, 0x7002) in fight and (0xae, 4530) in fight and request(fight, 9, 8), "Fiend Haunt")
    return chests


def check_network(events, pages):
    network = events["tusinsel"]
    select = instructions(network, 5, 4)
    for room, name, worker, entry in CONNECTIONS:
        require(transfers(select, room) and transfers(instructions(events[name], worker, entry), 285),
                (room, name, "CommSphere"))
    # The four required calls set distinct bits. On return the selector checks
    # the same byte before setting the bridge's conversation flag.
    status = instructions(network, 4, 1)
    for bit in (1, 2, 4, 8):
        write = [(0xa2, 13), (0xae, bit), (3, None), (0xa3, 13)]
        test = [(0xa2, 13), (0xae, bit), (5, None)]
        require(any(select[i:i+4] == write for i in range(len(select)-3))
                and any(status[i:i+3] == test for i in range(len(status)-2)), ("connection bit", bit))
    require((0xa3, 12) in status, "network completion")
    require(all(shows(select, page) for page in (0, 1, 2, 3, 5, 6)), "connection messages")
    for page in (4, 7, 8, 9, 10, 12):
        require(all(bytes((0x10, choice)) in pages["tusinsel", page] for choice in (0x30, 0x31)),
                ("network choices", page))
    back = instructions(network, 11, 2)
    require(transfers(back, 251) and transfers(back, 242), "return to bridge")

    broadcast = instructions(events["lucaiwa0102"], 56, 1)
    for room, name, worker, entry in BROADCASTS:
        require(transfers(broadcast, room) and transfers(instructions(events[name], worker, entry), 285),
                (room, name, "broadcast"))
    # These scripts can return to the selector. No direct connection is established.
    for room, name, worker in ((48, "djyt0100", 32), (238, "bika1200", 57)):
        require(not transfers(select, room) and transfers(instructions(events[name], worker, 1), 285),
                (room, name, "return only"))


def check_investigation(events, pages):
    for _, name, back, switch, camera, call, view, first in INVESTIGATION:
        event = events[name]
        choices = instructions(event, switch, 6)
        require(transfers(instructions(event, back, 1), 285)
                and all(transfers(choices, room) for room, *_ in INVESTIGATION), (name, "switch"))
        require(all(bytes((0x0b, icon)) in pages[name, call] for icon in (0x31, 0x36)),
                (name, "switch and call Rin"))
        require(shows(instructions(event, camera, 7), view)
                and all(bytes((0x0b, icon)) in pages[name, view] for icon in (0x40, 0x33, 0x37)),
                (name, "camera"))
        # Six or seven dynamic destinations followed by a literal Cancel row.
        for page, slots in ((first, 7), (first+1, 6)):
            body = pages[name, page]
            require(shows(choices, page)
                    and all(bytes((0x10, row, 0x12, row)) in body for row in range(0x30, 0x30+slots))
                    and bytes((0x10, 0x30+slots)) in body, (name, page, "camera choices"))


def offers(ops, page):
    return any(call == (0xd8, 0x13b) and ops[i-6] == (0xae, page)
               for i, call in enumerate(ops) if i >= 6)


def check_progression(events, pages):
    for name in ("hiku2903", "hiku3400"):
        bridge = events[name]
        require(request(instructions(bridge, 8, 2), 24, 4)
                and transfers(instructions(bridge, 24, 4), 285), (name, "Shinra"))
        require(request(instructions(bridge, 7, 32), 24, 6)
                and request(instructions(bridge, 24, 6), 26, 67), (name, "Buddy"))
        # Buddy opens the Moonflow question as an ordinary field window.
        hunt = instructions(bridge, 7, 40)
        require(transfers(hunt, 176) and all(shows(hunt, p) for p in (239, 240, 241)),
                (name, "Moonflow"))
        for local, entry in ((3, 42), (7, 45)):
            ops = instructions(bridge, local, entry)
            require(transfers(ops, 176) and offers(ops, 231), (name, local, entry, "landing"))
        show = instructions(bridge, 9, 12)
        require(request(show, 24, 9) and offers(show, 249)
                and transfers(instructions(bridge, 24, 9), 283), (name, "concert"))
        require(request(instructions(bridge, 8, 38), 24, 11)
                and transfers(instructions(bridge, 24, 11), 265), (name, "transmission"))
        for entry, page in ((24, 28), (38, 39), (67, 62), (118, 113), (147, 148)):
            require(shows(instructions(bridge, 26, entry), page), (name, entry, page))

    for name in ("hiku3000", "hiku3500"):
        cabin = events[name]
        result = instructions(cabin, 35, 2)
        require(request(instructions(cabin, 26, 6), 35, 2) and shows(result, 103),
                (name, "rehearsal result"))
        # Rhythm, fitness, synch and total use slots 1 through 4 in window 1.
        for slot, variable in enumerate((42, 41, 43, 34), 1):
            setter = [(0xae, 1), (0xae, slot), (0xae, 1), (0x9f, variable), (0xd8, 0x9e)]
            require(bytes((0x12, 0x30+slot)) in pages[name, 103]
                    and any(result[i:i+5] == setter for i in range(len(result)-4)), (name, slot))
    for name, worker, entry, page in (
        ("hiku2800", 35, 11, 9), ("hiku3200", 35, 11, 9), ("hiku3100", 38, 27, 21),
        ("genk0000", 27, 14, 64), ("genk0000", 31, 7, 71), ("genk0000", 31, 38, 95),
        ("genk0000", 31, 39, 96), ("genk0000", 31, 40, 97), ("genk0000", 31, 35, 94),
        ("genk0100", 40, 2, 86), ("genk0400", 10, 2, 71), ("genk0400", 11, 2, 74),
        ("genk1500", 6, 2, 0), ("genk1600", 25, 9, 67), ("genk1600", 25, 17, 75),
        ("kami0000", 59, 8, 2), ("kami0000", 13, 2, 106), ("kami0300", 12, 2, 69),
    ):
        require(shows(instructions(events[name], worker, entry), page), (name, worker, entry, page))
    for name, worker, entry, room in (
        ("missionsel", 23, 7, 57), ("missionsel", 23, 8, 96), ("genk1000", 17, 2, 66),
        ("genk1000", 17, 3, 61), ("genk1600", 22, 8, 206), ("kami0000", 59, 9, 251),
        ("kamilive", 30, 6, 286), ("ikaisphere", 8, 1, 242),
    ):
        require(transfers(instructions(events[name], worker, entry), room), (name, worker, entry, room))


def replay(path):
    tables = {t: list(bindings(t, 4)) for t in ("triggers", "controls", "chests", "actors")}
    fields = {name for table in tables.values() for name, *_ in table}
    names = fields | {name for _, name, _, _ in CONNECTIONS}
    names.update(name for _, name, *_ in BROADCASTS + INVESTIGATION)
    names.update(("missionsel", "tusinsel", "kamilive", "movplay", "ikaisphere",
                  "genk0200", "genk1000", "genk1100", "kami0400", "djyt0100", "bika1200"))
    no_bank = {"genk0200", "genk0600", "genk0900", "genk1300", "kami1000", "bika1200"}
    events, pages = read_fields(path, names, no_bank)
    check = binding_checker(events, previous_bindings(), require)
    exits = check_crossings(events, check, tables["triggers"])
    actors, callbacks = check_actors(events, check, tables["actors"])
    chests = check_plains(events, check, tables)
    check_network(events, pages)
    check_investigation(events, pages)
    check_progression(events, pages)
    digits = {key for key, page in pages.items() if b"\x10\x53" in page}
    require(digits == {("nagi0000", i) for i in (335, 340, 382)}, digits)
    require(sum(b"\x10\x30" in page for page in pages.values()) == 612, "choice row zero")
    require(sum(b"\x0b\x40" in page for page in pages.values()) == 28, "direction artwork")
    clocks = {key for key, page in pages.items() if b"\x12\xe2" in page}
    require(clocks == {("mihn0400", 2), ("mihn0500", 2), ("mihn0600", 4)}, clocks)
    counts = (len(names), len(pages), len(tables["triggers"]), exits, len(tables["controls"]),
              chests, len(tables["actors"]), callbacks, actors)
    require(counts == (62, 7635, 31, 7, 1, 5, 48, 40, 40), counts)
    print(f"PASS Chapter 4 archive. {len(names)} scripts, {len(fields)} with new bindings, "
          f"{len(pages)} English records, {len(CONNECTIONS)} direct CommSphere destinations, "
          f"{len(BROADCASTS)} Luca broadcasts, {len(INVESTIGATION)} investigation fields, "
          f"{counts[2]} crossings ({exits} exits), {counts[4]} control, {chests} chests, "
          f"{counts[6]} model bindings for {callbacks} callbacks on {actors} Talk targets.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Path to FFX2_Data.vbf")
    replay(parser.parse_args().archive)
