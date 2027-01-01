"""Verify optional HUD producers and US page contracts directly in the installed VBF."""
import argparse
from pathlib import Path
import re
import struct

from ffx2_chapter1_replay import NATIVE, Vbf, parse_event, u32


def require(ok, where):
    if not ok:
        raise ValueError(f"unexpected optional activity data at {where}")


def op(code, operand):
    return struct.pack("<BH", code, operand)


def literals(*args):
    return b"".join(op(0xae, arg) for arg in args)


def var(index):
    return op(0x9f, index)


def setter(slot, index, kind, expr):
    return literals(slot, index, kind) + expr + op(0xd8, 0x9e)


def fields(slot, first, kinds, variables):
    return b"".join(setter(slot, n, kind, var(index))
                    for n, (kind, index) in enumerate(zip(kinds, variables, strict=True), first))


def activity_inputs(path):
    archive = Vbf(path)
    entries = {entry.name: entry for entry in archive.entries}

    def read(name):
        return archive.read(entries["ffx_ps2/ffx2/master/" + name])

    def call(event, pc, opcode, *args):
        code = bytes.fromhex(event["code"])
        stack = b"".join(struct.pack("<BH", 0xae, arg) for arg in args)
        if code[pc - len(stack):pc + 3] != stack + struct.pack("<BH", 0xd8, opcode):
            raise ValueError(f"{event['script']} unexpected CALL at {pc:#x}")

    def message(event, index):
        name = event["script"]
        bank = read(f"new_uspc/event/obj_ps3/{name[:2]}/{name}/{name}.bin")
        packed = u32(bank, 8 * index)
        offset = (packed & 0xffff) | ((packed >> 4) & 0x30000)
        return bank[offset:bank.index(b"\0", offset)]

    rooms = archive.read(entries["ffx_ps2/ffx2/proj/event/jp/header/eventid.bin"])
    return read, call, message, rooms


def check_optional(read, call, message, rooms):
    bindings = re.findall(r'\{(\d+),"(\w+)",(\d+),(\d+),(0x\w+),(0x\w+)\}',
                          (NATIVE / "ffx2_optional_rooms.inc").read_text(encoding="utf8"))
    events, code, descriptors = {}, {}, {}
    # The second lock uses only the existing number hook, so it has no polling row.
    bindings.append(("190", "bsil0800", "24160", "32", "0x80c", "0x7ab0"))
    for key, name, length, count, table, data in bindings:
        room = int(key)
        start, size = struct.unpack_from("<II", rooms, room * 8)
        require(rooms[start:start+size].rstrip(b"\0").decode() == name, room)
        raw = read(f"jppc/event/obj/{name[:2]}/{name}/{name}.ebp")
        chunk = raw[u32(raw, 4):]
        event = events[room] = parse_event(raw)
        code[room] = bytes.fromhex(event["code"])
        pool = u32(chunk, u32(chunk, 0x38) + 0x14)
        require((event["script"], len(code[room]), len(event["workers"]), event["workers"][0]["type"],
                 pool, u32(chunk, 0x20)) == (name, int(length), int(count), 1, int(table, 0), int(data, 0)), name)
        if room in range(120, 127) or room in (136, 189):
            descriptors[room] = chunk[pool:pool+8*278]
    require(len(events) == len(bindings) == 42, "unique bindings")

    def descriptor(room, index, kind, size=1):
        require(struct.unpack_from("<II", descriptors[room], 8*index) == (kind, size), (room, index))

    def page(room, slot, index, size, *tokens):
        require(literals(slot, index) + op(0xd8, 0x64) in code[room], (room, slot, index, "open"))
        text = message(events[room], index)
        require(len(text) == size and all(text[p:p+2] == bytes((0x12, 0x30+i)) for p, i in tokens),
                (room, index, "page"))
        return text

    def at(room, pc, pattern):
        require(code[room][pc:pc+len(pattern)] == pattern, (room, hex(pc)))

    for index in (18, *range(25, 88)):
        page(188, 2, index, 56, (42, 2), (48, 0), (54, 1))
    page(188, 0, 20, 67, (63, 0))
    at(188, 0x753d, fields(2, 0, [44, 46, 43], [64, 0, 128]))
    require(setter(0, 0, 43, var(225)) in code[188], "selections remaining")
    descriptor(189, 224, 0x0c000006)
    descriptor(189, 262, 0x5c00004c)
    descriptor(189, 277, 0x5c00008c)
    at(189, 0x2065d, literals(1) + op(0xa0, 224))
    at(189, 0x277d0, literals(0) + op(0xa0, 262))
    at(189, 0x28de2, var(262) + var(206) + b"\x14" + op(0xa0, 262))
    at(189, 0x2cf7, setter(0, 0, 43, var(262)))
    at(189, 0x202ea, setter(0, 1, 43, var(277)) +
       b"".join(setter(0, n, 43, var(277) + literals(n) + b"\x16") for n in (2, 3)))
    for index in (0, 1):
        page(189, 0, index, 31, (5, 0), (16, 1), (23, 2), (26, 3))
    at(189, 0x25b72, fields(3, 0, [43]*11, [264, 265, 263, *range(266, 274)]))
    at(189, 0x6163, fields(3, 11, [43, 44, 44], [340, 341, 342]))
    count = [(62, 5), (68, 6)]
    for index, size, echoes in [(2, 53, []), (3, 75, count), (4, 75, [(65, 7), (71, 8)]),
                                (5, 96, count+[(86, 7), (92, 8)]), (78, 53, [])]:
        page(189, 3, index, size, (9, 0), (12, 1), (23, 13), (26, 12), (29, 11), (41, 2), (44, 4), *echoes)
    at(189, 0x1ff4ad, fields(5, 0, [43]*3, [206, 193, 197]))
    for index, size in enumerate([79, 78, 78, 78, 78, 76, 82, 73, 73, 78, 78, 83, 79, 78], 350):
        row = page(189, 5, index, size, (23, 0), (33, 1), (47, 2))
        require(row[6:8] == b"\x54\x7d" and row[67:69] in
                (b"GG", b"\x60\x84", b"Vx", b"R~", b"X\x83", b"ap", b"RH", b"\\\x84"), index)
    page(189, 5, 364, 18)
    for index, size in enumerate([43, 43, 47, 47, 46, 40, 40, 45, 45], 365):
        row = page(189, 5, index, size, (24, 0))
        if index < 369:
            require(row[35:38] == bytes((0x45 if index % 2 else 0x47, 0x12, 0x31)), index)
    print("PASS: X-2 optional bindings (41 HUD rooms and one lock) and Sphere Break selection, sum, multiples, echo, clock and focus")

    for room, index, pc, first in zip(range(233, 241), [0, 62, 0, 0, 0, 60, 0, 0],
                                      [0xa529, 0x60a5e, 0x6944, 0x58a4, 0xa4aa, 0x56760, 0x698c, 0x7cf9],
                                      [126, 211, 88, 83, 126, 195, 76, 85], strict=True):
        call(events[room], pc, 0x64, 2, index)
        at(room, pc+121, fields(2, 0, [43, 44, 44], range(first, first+3)))
        if room not in (238, 239):  # No local US bank. Native still requires an exact timer page.
            p = 2 if room == 234 else 0
            text = page(room, 2, index, p+18, (p+8, 2), (p+11, 1), (p+14, 0))
            require(text[p+2:p+4] == b"\x88\x63" and text[-2:] == b"\x0a\x41", room)
    for pc in (0x10011, 0x100b6, 0x1015b):
        call(events[284], pc, 0x262, 60, 0)
        call(events[284], pc+6, 0x264, 4)
    require(page(284, 3, 14, 9)[5:7] == b"\x12\xe2", "sand")
    for room, index, pc in [(37, 2, 0x197ca), (38, 2, 0x8acf), (39, 4, 0x12d8c), (41, 5, 0xaec8)]:
        call(events[room], pc, 0x264, 4)
        chase = room == 41
        require(page(room, 3 if chase else 5, index, 35 if chase else 21)[-2:] ==
                (b"\x12\xe1" if chase else b"\x12\xe2"), room)
        if room != 39:
            page(room, 7, 6 if chase else 3, 67, (33, 0), (65, 1))
            for n in (0, 1):
                require(literals(7, n, 44) in code[room], (room, "machina"))
    print("PASS: X-2 digging (8 producers, 6 local US banks), Passage of Sand, Mi'ihen chase and standings")

    course = [(120, 27, 30, 33, 3), (121, 3, 6, 8, 0), (122, 4, 7, 9, 1), (123, 3, 6, 8, 5),
              (124, 15, 18, 21, 1), (125, 7, 10, 12, 56), (126, 39, 43, 45, 81), (136, 6, 8, 11, 11)]
    for room, ticks, hp, flags, index in course:
        descriptor(room, ticks, 0x50000180)
        descriptor(room, ticks+1, 0x20000184)
        descriptor(room, hp, 0x3000018a)
        descriptor(room, hp+1, 0x3000018c)
        descriptor(room, flags, 0x01000192, 2)
        flag = literals(0) + op(0xa2, flags)
        gate = flag + literals(16) + b"\x05\x19\x19" + op(0xd7, 1) + flag + literals(8) + b"\x05\x19\x19\x19" + op(0xd7, 2)
        require(gate + var(ticks) + literals(1) + b"\x15" + op(0xa0, ticks) in code[room] and
                var(ticks) + literals(30) + b"\x17" + literals(60) + b"\x18" in code[room], room)
        for field in (ticks+1, hp, hp+1):
            require(var(field)+literals(10)+b"\x18\x2c" in code[room], (room, field))
        require(page(room, 0, index+1, 19)[3:5] == b"R~" and page(room, 0, index+2, 13)[3:5] == b"cX", room)
    for room, index, pc in [(190, 28, 0x23ad), (100, 335, 0x2afa8), (100, 340, 0x2b26f), (100, 382, 0x2ce5f)]:
        slot, x, y = (3, 250, 400) if room == 190 else (2, 256, 224)
        at(room, pc, literals(slot, index, 0, 0, 0, x, y, 4) + op(0xb5, 0x139))
        require(b"\x10\x53" in message(events[room], index), (room, index))
    page(190, 0, 29, 18)
    page(190, 0, 30, 19)
    print("PASS: X-2 eight Gunner's Gauntlet HUDs, second cipher and three credit inputs")

    for room, index, first in [(57, 65, 34), (58, 89, 17), (60, 80, 26), (69, 61, 34)]:
        slot = 3 if room == 60 else 2
        page(room, slot, index, 46, (31, 0), (40, 1), (44, 2))
        require(code[room].count(fields(slot, 0, [44, 44, 47], range(first, first+3))) == 11, (room, "sales"))
    page(167, 1, 83, 25, (23, 0))
    require(setter(1, 0, 44, var(34)) in code[167], "balloons")
    page(212, 2, 290, 23, (21, 0))
    page(212, 2, 298, 28, (26, 0))
    require(setter(2, 0, 1, literals(5) + var(47) + literals(1) + b"\x14\x15") in code[212], "ranch")
    for room, index, inp, hit, miss in [(96, 82, 102, 122, 130), (98, 76, 90, 35, 56)]:
        for slot in (4, 7):
            page(room, slot, index, 38, (13, 0), (24, 1), (36, 2))
            require(fields(slot, 1, [47, 43], [hit, miss]) in code[room], (room, slot, "tower"))
        page(room, 1, inp, 14)
        for icon in ([*range(83, 93), 100, 101] if room == 96 else range(78, 90)):
            require(page(room, 2, icon, 5)[3] == 11, (room, icon))
    for room, size in enumerate([21, 21, 20, 21, 27, 20, 18, 25, 21], 297):
        hp = 13 if room == 297 else 7 if room == 305 else 8
        require(page(room, 6, hp, size, (size-4, 0))[-10:-8] == b"\x57\x5f", room)
        page(room, 7, hp+1, 34, (14, 0), (30, 1))
        for index in (hp-1, hp+2, hp+3):
            legend = page(room, 3, index, 95, (91, 0))
            require(legend[23:25] == b"\x0b\x35" and legend[54:56] == b"\x0b\x33", (room, index))
        ammo = 8 if room in (297, 300, 301, 304, 305) else 7
        for record in (setter(3, 0, 44, var(ammo)), setter(6, 0, 43, var(ammo+2)),
                       setter(7, 0, 43, var(ammo+3)), setter(7, 1, 43, var(ammo+6)+literals(1)+b"\x15")):
            require(record in code[room], (room, "duel resources"))
    print("PASS: X-2 ticket sales, balloons, Clasko, calibration and nine Cactuar duels")

    for index, size, offsets in [(218, 167, [22, 54, 80, 104, 121]), (221, 175, [26, 31, 63, 89, 113, 130]),
                                 (234, 157, [32, 58, 82, 102, 111])]:
        page(100, 3, index, size, *((p, i) for i, p in enumerate(offsets)))
    require(fields(3, 1, [43, 1, 1, 45], range(107, 111)) in code[100], "win")
    require(fields(3, 0, [1, 1, 43, 1, 1, 45], [545, 546, *range(107, 111)]) in code[100], "double")
    require(fields(3, 0, [43, 1, 1, 1, 45], [107, 108, 109, 126, 110]) in code[100], "stake")
    for index, pc in [(241, 0x645ed), (245, 0x65579)]:
        require(page(100, 2, index, 173, (10, 0), (42, 1))[159:161] == b"\x0b\x35", index)
        at(100, pc, fields(2, 0, [49, 49], [156, 126]))
    page(100, 4, 244, 21, (19, 0))
    page(100, 5, 8, 32, (25, 0))
    require(code[100].count(setter(4, 0, 46, var(149))) >= 2, "run updates")
    at(100, 0x47e55, setter(5, 0, 46, var(152)))
    for index, delta in [(31, 1), (32, 0)]:
        page(100, 1, index, 110+delta, (23, 0), (43, 1), (61, 2), (75, 5), (91, 3), (94+delta, 4), (108+delta, 6))
    at(100, 0x4fc5e, setter(1, 0, 1, op(0xaf, 14)) + fields(1, 1, [45, 45, 45, 43, 1, 1], [240, 243, 244, 245, 255, 256]))
    page(100, 3, 419, 33, (9, 0), (12, 1), (19, 2))
    page(100, 4, 420, 22, (9, 0), (20, 1))
    at(100, 0x39922, fields(4, 0, [44, 44], [270, 272]))
    print("PASS: X-2 Calm Lands wagers, countdown, tally, monkey weights, Gull Force hits and misses")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    check_optional(*activity_inputs(parser.parse_args().archive))
