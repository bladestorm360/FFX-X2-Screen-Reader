"""Check required X-2 story cues against the installed archive, in memory only."""
import re
import struct

from ffx2_chapter1_replay import NATIVE, instructions, parse_event, request, u32
from ffx2_chapter2_replay import shows


def require(ok, source):
    if not ok:
        raise ValueError(f"unexpected story cue data at {source}")


def check_story(read, call, message, rooms):
    events = {}

    def load(name):
        if name not in events:
            raw = read(f"jppc/event/obj/{name[:2]}/{name}/{name}.ebp")
            event = parse_event(raw)
            require(event["script"] == name, name)
            events[name] = event, raw[u32(raw, 4):]
        return events[name]

    # Replay the actual native binding table. Never write a copy of game data.
    bindings = re.findall(r'\{(\d+),"(\w+)",(\d+),(\d+),(0x\w+),(0x\w+)\}',
                          (NATIVE / "ffx2_story.hpp").read_text(encoding="utf8"))
    require(len(bindings) == 7, "binding count")
    for room, name, length, count, table, data in bindings:
        offset, size = struct.unpack_from("<II", rooms, 8 * int(room))
        require(rooms[offset:offset+size].rstrip(b"\0").decode() == name, room)
        event, chunk = load(name)
        head = u32(chunk, 0x38)
        require((len(event["code"]) // 2, len(event["workers"]), event["workers"][0]["type"],
                 u32(chunk, head + 0x14), u32(chunk, 0x20)) ==
                (int(length), int(count), 1, int(table, 0), int(data, 0)), name)

    def descriptors(name, local, *records):
        event, chunk = load(name)
        table = u32(chunk, u32(chunk, 0x38) + 0x14)
        require(table == u32(chunk, u32(chunk, 0x38+local*4) + 0x14), (name, local))
        for index, spec, count in records:
            require(struct.unpack_from("<II", chunk, table + 8*index) == (spec, count), (name, index))
        return event

    def page(name, i):
        return message(load(name)[0], i)

    def layout(name, i, length, **tokens):
        data = page(name, i)
        require(len(data) == length and all(data[int(k[2:]):].startswith(bytes.fromhex(v))
                for k, v in tokens.items()), (name, i))

    # Field text and navigation already own the objectives, choices and crossings.
    for name, pc, i in (("zkrn0100", 0x7fb2, 46), ("ptkl2100", 0x19c62, 0),
                        ("kino0400", 0x4a8d, 0), ("mtgz1300", 0x91fb, 2),
                        ("bika0800", 0x1387e, 195), ("guad0600", 0x540b, 33),
                        ("guad0800", 0xc93e, 6), ("bsyt0000", 0x5183, 0),
                        ("klyt0300", 0xbfc4, 0), ("djyt0100", 0xfa1c, 0),
                        ("genk0000", 0xd034, 64), ("kami0000", 0x1b5c8, 2),
                        ("wegn0000", 0x2e3d9, 57)):
        event, _ = load(name)
        call(event, pc, 0x64, i)
        require(page(name, i), name)
    for name, i, order in (("dome0600", 12, b"02341"), ("klyt0000", 8, b"0123"),
                           ("klyt0100", 16, b"0123"), ("guad0800", 8, b"01"),
                           ("guad0800", 12, b"01"), ("wegn0000", 10, b"01")):
        require(b"".join(re.findall(rb"\x10(.)", page(name, i))) == order, (name, i))
    for i in range(29, 32):
        require(b"\x10\x30" in page("ikai0900", i), ("island", i))

    door, _ = load("bsil0200")
    for mask in range(16):
        call(door, 0x1ff0a+0x36*mask, 0x64, 1, 5+mask)
        places = b"".join(bytes((0x12, 0x30+i)) if mask & (8 >> i) else b"\x44" for i in range(4))
        require(page("bsil0200", 5+mask)[20:] == b"\x4a\x3a" + places, ("cipher mask", mask))
    layout("bsil0200", 21, 34, at32="1053")
    layout("bsil0200", 22, 18, at17="3b")
    layout("bsil0200", 23, 19, at18="48")
    require((0xb5, 0x139) in instructions(door, 10, 2), "first door entry")
    for pc, i in ((0x2031e, 22), (0x203b2, 23)):
        call(door, pc, 0x64, 0, i)
    print("PASS: required story field objectives, Besaid masks and lock, choices and islands.")

    for name, first in (("hiku3000", 52), ("hiku3500", 53)):
        cabin = descriptors(name, 36, (22, 0x5c000000, 1), (32, 0x5c000028, 1), (33, 0x5c00002c, 1))
        for i, (actor, entry) in enumerate(((14, 8), (16, 8), (17, 7))):
            require(request(instructions(cabin, first+i, 2), actor, entry) and
                    instructions(cabin, actor, entry)[:4] == [(0x9f, 22), (0xae, 1), (0x14, None), (0xa0, 22)],
                    (name, "musician", actor))
        beat = instructions(cabin, 36, 2)
        for variant in (0, 1):
            require(any(beat[i:i+9] == [(0xae, 2-variant), (0xa0, 33), (0x9f, 32), (0xae, 1),
                    (6, None), (0xd7, beat[i+5][1]), (0xae, 23), (0xd8, 0x800f), (0xae, 23)]
                    and beat[i+9:i+11] == [(0xae, variant), (0xd8, 0x801d)] for i in range(len(beat)-10)),
                    (name, "beat", variant))
        require(re.findall(rb"\x12(.)", page(name, 103)) == [b"1", b"2", b"3", b"4"], name)
    passage = descriptors("guad0800", 47, (13, 0x0100008f, 6))
    for entry, bit in enumerate((8, 16, 32, 128), 14):
        ops = instructions(passage, 47, entry)
        require(any(ops[i:i+6] == [(0xae, 1), (0x2b, None), (0xa2, 13), (0xae, bit), (3, None), (0xa3, 13)]
                    for i in range(len(ops)-5)), ("override", entry))
    for pc, i, size in ((0x8608, 20, 18), (0x8969, 24, 16)):
        call(load("stbv0400")[0], pc, 0x64, 1, i)
        layout("stbv0400", i, size, at3="0b37")
    for i, pc in enumerate((0xd2c2, 0xd30d, 0xd358), 15):
        call(load("stbv0300")[0], pc, 0x64, 1, i)
    print("PASS: both Cabins, rehearsal beats and results, Chateau overrides, Bevelle locks and platform prompts.")

    gate = descriptors("ptkl2100", 87, *((i, 0x0c000002+i-44, 1) for i in range(44, 48)))
    layout("ptkl2100", 9, 59, at5="0b35", at22="0b33", at40="0b36")
    layout("ptkl2100", 11, 36, at5="0b35", at21="0b33")
    code = bytes.fromhex(gate["code"])
    require(code[0x27ba3:0x27bb2] == bytes.fromhex("9f2c00 ae0100 06 9f2d00 ae0100 06 02"), "gate conditions")
    for pc, result in ((0x27bbe, 1), (0x27cc3, 2)):
        require(code[pc-3:pc+3] == struct.pack("<BHBH", 0xae, result, 0xa0, 47), pc)
    layout("klyt0000", 76, 10, at3="0b36")
    for name, first in (("klyt0900", 10), ("klyt1700", 10), ("djyt0600", 31)):
        layout(name, first, 10, at3="0b35")
        layout(name, first+1, 8, at3="0b35")
    djose = descriptors("djyt0600", 43, (2, 0x010000e9, 1))
    for i in range(43, 48):
        ops = instructions(djose, i, 2)
        require(any(ops[j:j+4] == [(0xa2, 2), (0xae, 4), (3, None), (0xa3, 2)]
                    for j in range(len(ops)-3)), ("altar", i))
    print("PASS: practice and real gate, timing flags and results, jumps, lifts and all five Djose switches.")

    network = descriptors("tusinsel", 11, (19, 0x5c000018, 1), (20, 0x5c00001c, 1))
    layout("tusinsel", 0, 57, at0="093003")
    call(network, 0xbd0, 0x64, 1, 0)
    for pc, layer, var, opcode in ((0x5e67, 26, 20, 0x8011), (0x5e7c, 10, 19, 0x801d)):
        require(bytes.fromhex(network["code"])[pc-3:pc+3] == struct.pack("<BHBH", 0x9f, var, 0xd8, opcode),
                ("network layer", layer))
    require(instructions(network, 11, 2)[1:4] == [(0xae, 0), (0x9f, 20), (0xd8, 0x8011)], "network cursor")
    jumps = network["workers"][5]["jumps"]
    for row, target in enumerate((127, 180, 282, 35, 44, 50, 58, 81, 96, 106, 234, 170, 100, 225, 145)):
        start = jumps[4+row*2]
        end = jumps[6+row*2] if row<14 else network["workers"][6]["entries"][0]
        require(struct.pack("<BHBHBH", 0xae, target, 0xae, 4 if row==8 else 0, 0xd8, 0x10b)
                in bytes.fromhex(network["code"])[start:end], ("network", row))
    print("PASS: CommSphere cursor, preview and fifteen destination branches.")

    keyboard = descriptors("wegn0000", 132, (28, 0x5c000054, 1),
                           *((i, 0x0c0000a1+i-62, 1) for i in range(62, 75)))
    layout("wegn0000", 18, 47, at3="0b480b42", at23="0b35", at39="0b36")
    for i, length, tag in ((17, 33, "8377"), (19, 32, "757e"), (20, 32, "7578")):
        layout("wegn0000", i, length, at8=tag)
    charset = read("jppc/ffx2_encoding/ffx2sjistbl_us.bin").decode("utf8")
    require(charset[0xec-0x30] == "\u2605" and charset[0x44-0x30] == "*", "high and missing glyphs")
    for i in (*range(2, 10), *range(11, 17), *range(21, 28)):
        layout("wegn0000", i, len(page("wegn0000", i)), at3="91")
        require(page("wegn0000", i)[-1] == 0x91, ("fragment", i))
    for place, worker in enumerate((117, 118, 119, 121, 122, 123, 124, 126, 127, 128, 129, 130)):
        move = instructions(keyboard, 132, 2+place)
        play = instructions(keyboard, worker, 2)
        require((0xae, 3+place) in play and (0xa0, 62) in play and (0xb5, 0x4d) in play, worker)
        for note in range(10):
            require(any(move[i:i+2] == [(0xae, note), (0xa0, 28)] and
                        any(move[j:j+2] == [(0xae, 25+note), (0xd8, 0x800f)] for j in range(max(0, i-16), i))
                        for i in range(len(move)-1)),
                    ("key", place, note))
        require((0xa0, 29+place) in play and (0xa0, 63+place) in play, ("play", place))
    for worker, first, count in ((120, 63, 3), (125, 66, 4), (131, 70, 5)):
        ops = instructions(keyboard, worker, 2)
        require([v for op, v in ops[:count*4-1] if op == 0x9f] == list(range(first, first+count))
                and shows(instructions(keyboard, worker-count, 2), 18),
                ("keyboard outcome", worker))
    print("PASS: all three keyboard legends, 12 note positions, pitch markers, confirmations and outcomes.")
