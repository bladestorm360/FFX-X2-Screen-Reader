"""Replay the Floating Ruins navigation against an installed FFX-2 archive."""
import argparse
import sys
from pathlib import Path
import math
from itertools import combinations
import re
import struct
import subprocess
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u32
from vbf import Vbf


# Independent landing samples. Flags are ATEL bank-zero bytes 99, 9a and 9b.
# Final number, when present, is the required active ATEL crossing.
UPPER = [
    (596, 1, "Jump point"), (555, 1, "Jump point"), (1348, 1, "Jump point"), (540, 1, "Climb point"),
    (549, 1, "Climb point"), (467, 1, "Gap jump"), (473, 1, "Gap jump"), (478, 1, "Gap jump"),
    (480, 1, "Return climb"), (479, 1, "Return climb"), (481, 1, "Return climb"),
    (485, 1, "Paine ledge", 61),
    (490, 3, "Stairs"), (1249, 3, "Stairs"), (1255, 3, "Foot of stairs"), (1271, 3, "Elevator room", 62),
    (528, 7, "Elevator controls"), (521, 7, "Elevator controls"),
    *[(face, 15, f"Base {action} {n}") for n, (face, action) in enumerate([
        (267, "drop"), (142, "drop"), (151, "drop"), (162, "drop"), (95, "drop"),
        (103, "jump"), (1312, "jump"), (185, "climb"), (127, "climb"), (71, "climb"),
        (1472, "climb"), (65, "climb"), (74, "climb")], 1)],
    (1204, 15, "Eastern passage", 64),
    (292, 0x7f, "Race jump"), (293, 0x7f, "Race jump"), (1176, 0x7f, "Race drop"), (40, 0x7f, "Race climb"),
    (312, 0x7f, "Entrance jump"), (1461, 0x7f, "Ruins doorway", 65),
    (1451, 0xff, "Ruins interior", 49), (1452, 0xff, "Ruins interior", 49), (4, 0x60ff, "Outer walkway", 66),
    (713, 0x62ff, "Jump command"), (783, 0x62ff, "Jump command"),
    (823, 0x62ff, "Tower climb 1"), (824, 0x62ff, "Tower climb 1"),
    (1259, 0x62ff, "Tower climb 2"), (1319, 0x62ff, "Tower climb 3"),
    (1321, 0x62ff, "Second jump command"), (972, 0x62ff, "End of race", 67), (947, 0x62ff, "End of race", 67),
    (1093, 0x16aff, "Upper jump"), (1107, 0x16aff, "Upper jump"), (996, 0x16aff, "Summit climb 1"),
    (1003, 0x16aff, "Summit climb 2"), (1007, 0x16aff, "Summit climb 3"),
    (975, 0x16aff, "Upper landing", 68), (988, 0x56aff, "Summit climb 4"),
    (1013, 0x56aff, "Summit climb 5"), (1018, 0x56aff, "Summit climb 6"),
    (986, 0x56aff, "Summit climb 7"), (983, 0x56aff, "Summit path", 52),
    (983, 0x26aff, "Summit approach", 69),
    (200, 15, "Fall. Lower ledge climb"),
    (108, 15, "Fall. Return to Base climb 8, first climb"),
    (107, 15, "Return to Base climb 8, second climb"),
    (106, 15, "Return to Base climb 8, third climb"),
    *[(face, 15, "Return to Base climb 9") for face in (113, 179, 183, 213)],
]
INTERIOR = [
    (52, 0xff, "Hall climb"), (102, 0xff, "First switch climb"),
    (260, 0xff, "Mysterious switch 1"), (322, 0x20ff, "First switch drop"),
    (285, 0x20ff, "Second switch climb"), (336, 0x20ff, "Mysterious switch 2"),
    (383, 0x60ff, "Second switch drop"), (361, 0x60ff, "Passage jump"),
    (441, 0x60ff, "Passage return climb"), (466, 0x60ff, "Pillar jump 1"),
    (2932, 0x60ff, "Pillar jump 2"), (2097, 0x60ff, "Pillar jump 3"),
    (2103, 0x60ff, "Exit climb"), (545, 0x60ff, "Far doorway", 20),
    (577, 0x60ff, "Gallery jump 1"), (2990, 0x60ff, "Gallery side climb"),
    (2972, 0x60ff, "Gallery jump 2"), (1899, 0x60ff, "Gallery jump 3"),
    (656, 0x60ff, "Gallery drop"), (790, 0x60ff, "Gallery climb 1"),
    (1905, 0x60ff, "Gallery climb 2"), (859, 0x60ff, "Gallery climb 3"),
    (919, 0x60ff, "Outer walkway", 22),
]


PATH = [(45, 0x56aff, "Summit", 19), (74, 0x27aff, "Summit", 19)]


def check_mission(read, event, interior, path, call, message, fixture):
    for room, slot, offset in ((event, 11, 0x1958), (interior, 3, 0xc20), (path, 4, 0x528)):
        name = room["script"]
        raw = read(f"jppc/event/obj/mt/{name}/{name}.ebp")[0x40:]
        header = struct.unpack_from("<I", raw, 0x38)[0]
        if (struct.unpack_from("<I", raw, header + 0x14)[0] != offset or
                struct.unpack_from("<II", raw, offset) != (0x20000a00, 1) or
                struct.unpack_from("<II", raw, offset + slot * 8) != (0x01000099, 2)):
            raise ValueError("ATEL bank-zero descriptor changed")
        if room is event and struct.unpack_from("<II", raw, offset + 12 * 8) != (0x0100009b, 1):
            raise ValueError("ATEL race outcome descriptor changed")
    # PUSH index, DUP, indexed read, PUSH mask, OR, indexed write.
    def sets_bit(room, pc, slot, index, mask):
        code = bytes.fromhex(room["code"])
        expected = struct.pack("<BHBBHBHBBH", 0xae, index, 0x2b, 0xa2, slot, 0xae, mask, 3, 0xa3, slot)
        if code[pc-11:pc+3] != expected:
            raise ValueError(f"{room['script']} progress write changed at {pc:#x}")
    for pc, mask in ((0xda28, 2), (0xdbd6, 4), (0xe118, 8), (0xebf3, 32), (0xee78, 128)):
        sets_bit(event, pc, 11, 0, mask)
    for pc in (0xf1ad, 0xf2f3):
        sets_bit(event, pc, 11, 1, 2)
    for pc, mask in ((0x16319, 1), (0x16343, 2), (0xf562, 4)):
        sets_bit(event, pc, 12, 0, mask)
    sets_bit(interior, 0xf9a, 3, 1, 32)
    sets_bit(interior, 0x10f2, 3, 1, 64)
    # Talk entry 2 dispatches the unpressed switch to controller 7.
    code = bytes.fromhex(interior["code"])
    for local, mask, entry in ((17, 32, 3), (18, 64, 4)):
        pc = interior["workers"][local]["entries"][2]
        if (code[pc:pc+10] != struct.pack("<BHBHBHB", 0xae, 1, 0xa2, 3, 0xae, mask, 5) or
                code[pc+19:pc+29] != struct.pack("<BHBHBHB", 0xae, 1, 0xae, 7, 0xae, entry, 0x36)):
            raise ValueError(f"switch {local} talk dispatch changed")
    if interior["workers"][7]["entries"][3] != 0xf04:
        raise ValueError("switch 1 prompt controller changed")
    call(interior, 0xf22, 0x64, 2, 0)
    call(interior, 0xf34, 0x6a, 2, 0)
    call(interior, 0xf4c, 0x13b, 4, 1, 0, 1, 256, 224, 4)
    if re.findall(rb"\x10(.)", message(interior, 1)) != [b"0", b"1"]:
        raise ValueError("switch 1 choice rows changed")
    for pc, index in ((0x1149a, 38), (0x11b36, 47), (0x1169b, 41)):
        call(event, pc, 0x64, 0, index)
        if message(event, index) != b"\x03":
            raise ValueError(f"blank slot-zero page {index} now has content")
    call(event, 0xeb79, 0x64, 1, 4)
    call(event, 0xe798, 0x14a, 3072, 0, 0)
    call(event, 0x159de, 0x11, 210, 0)
    call(event, 0x15b5e, 0x11, 207, 0)
    call(event, 0xf79f, 0x11, 207, 0)
    call(interior, 0x1f7d, 0x11, 179, 3)
    call(interior, 0x1f95, 0x11, 210, 3)
    call(interior, 0x208d, 0x11, 179, 3)
    call(path, 0x19f8, 0x14a, 1281, 0, 0)
    call(path, 0x2b7e, 0x11, 179, 7)
    call(path, 0x2c27, 0x11, 208, 0)
    # Pin the interaction cylinders used by the endpoint assertions.
    for room, local, expected in ((event, 45, (35.32, 69.99, -35.20)),
                                  (interior, 17, (-82.02, -39.97, 138.20)),
                                  (interior, 18, (81.43, -29.98, 139.74))):
        worker = room["workers"][local]
        code = bytes.fromhex(room["code"])
        pc = worker["entries"][0]
        if (worker["type"] != 3 or code[pc:pc+9:3] != b"\xaf"*3 or
                code[pc+9:pc+12] != b"\xd8\x57\x00" or code[pc+15] != 0xaf or
                code[pc+18:pc+21] != b"\xd8\x58\x00"):
            raise ValueError(f"unexpected interaction setup for {local}")
        x, y, z, radius = [worker["floats"][struct.unpack_from("<H", code, pc+i)[0]] for i in (1, 4, 7, 16)]
        if math.dist((x, y, z), expected) > .01 or radius != 10.5:
            raise ValueError(f"unexpected interaction range for {local}")
    for room, cases, counts in ((event, UPPER, (1492, 1264)), (interior, INTERIOR, (3031, 1828)),
                                (path, PATH, (204, 157))):
        replay_floor(read, room, cases, counts, fixture)


def replay_floor(read, room, cases, counts, fixture):
    name = room["script"][:6]
    data = read(f"jppc/map/mtgz/{name}/bin/mapout.vpa")
    def word(at):
        return struct.unpack_from("<I", data, at)[0]
    root = word(0x18)
    scale = struct.unpack_from("<f", data, root + 12)[0] / 10
    table = root + word(root + 28)
    faces = struct.unpack_from("<H", data, table + 8)[0]
    vertices = struct.unpack_from("<H", data, root + 10)[0]
    if (faces, vertices) != counts:
        raise ValueError("unexpected mission floor")
    tri, vert = root + word(table + 12), root + word(root + 24)
    mesh = data[tri:tri+16*faces] + data[vert:vert+8*vertices]
    def triangle(index):
        return struct.unpack_from("<6hI", data, tri + 16 * index)
    def point(index):
        return tuple(n / scale for n in struct.unpack_from("<3h", data, vert + 8 * index))
    def center(index):
        return [sum(a) / 3 for a in zip(*(point(k) for k in triangle(index)[:3]))]

    # Independently check the chain. Traverse only the source rim's wall or
    # group-15 span, then ordinary floor to the next test start. A route to
    # a rim alone cannot establish that it leads to the right terrace.
    def connector(index):
        a, b, c = (point(k) for k in triangle(index)[:3])
        return (triangle(index)[6] & 127 == 15 or
                abs((b[0]-a[0])*(c[2]-a[2])-(b[2]-a[2])*(c[0]-a[0])) < .01 or
                any(math.hypot(p[0]-q[0], p[2]-q[2]) < .1*abs(p[1]-q[1])
                    for p, q in combinations((a, b, c), 2)))

    def connected(start, span):
        seen, queue = set(), [start]
        while queue:
            i = queue.pop()
            if i < 0 or i in seen or triangle(i)[6] & 127 == 14 or connector(i) != span:
                continue
            seen.add(i)
            queue.extend(triangle(i)[3:6])
        return seen

    def seam(i, j):
        p, q = (point(k) for k in set(triangle(i)[:3]) & set(triangle(j)[:3]))
        return [(u + v)/2 for u, v in zip(p, q)]

    # Sample just inside the adjoining floor, not just a convenient face
    # elsewhere on the same terrace. Choose the closest exit of a wide wall.
    arrivals = []
    def arrive(connector_face, target, origin):
        landing = connected(target[0], False)
        edges = [(seam(i, j), j) for i in connected(connector_face, True)
                 for j in triangle(i)[3:6] if j in landing]
        if not edges:
            raise ValueError(f"no landing from {connector_face} to {target[2]}")
        rim, face = min(edges, key=lambda pair: math.dist(origin, pair[0]))
        inside = [a + .05*(b-a) for a, b in zip(rim, center(face))]
        arrivals.append(((face, *target[1:]), inside))
        return rim

    source = Path(__file__).parents[1] / "ffx2_gagazet_steps.inc"
    marks = re.split(r"// (?:Interior|Summit path)\.", source.read_text())
    stops = {}
    for row in marks[{"mtgz12": 0, "mtgz14": 1, "mtgz17": 2}[name]].splitlines():
        if not row.startswith("STOP("):
            continue
        label = row.split('"')[1]
        action = row.split(",")[1]
        stops[label] = action
        if action not in ("Release", "Hold"):
            continue
        a, b = (int(value) for value in row.split("//")[1].split("/"))
        if b not in triangle(a)[3:6]:
            raise ValueError(f"{label} has no adjoining connector")
        start = next(i for i, case in enumerate(cases) if case[2] == label)
        if label in ("Passage return climb", "Return climb"):
            next_case = next(case for case in cases if case[0] == (361 if name == "mtgz14" else 478))
        elif label == "Return to Base climb 8, third climb":
            next_case = next(case for case in cases if case[0] == 185)
        elif label == "Return to Base climb 9":
            next_case = next(case for case in cases if case[0] == 127)
            if connected(113, False) != {113, *range(169, 184), 192, 201, 202, 203, 211, 212, 213}:
                raise ValueError("unexpected lower terrace below Base climb 9")
        else:
            next_case = next(case for case in cases[start+1:] if case[2] not in (label, "Gallery side climb"))
        landing = connected(next_case[0], False)
        if any(a not in connected(case[0], False) for case in cases if case[2] == label) or a in landing:
            raise ValueError(f"{label} is on the wrong terrace")
        mid = seam(a, b)
        opposite = arrive(b, next_case, mid)
        if triangle(b)[6] & 127 != 15:
            if math.hypot(mid[0]-opposite[0], mid[2]-opposite[2]) > .3:
                raise ValueError(f"{label} lands on a different wall")
            rise = mid[1] - opposite[1]
            if rise > 30 or (rise < -3) != (action == "Release" or label in ("Gap jump", "Passage jump")):
                raise ValueError(f"{label} has the wrong climb/drop direction")
        elif action != "Hold":
            raise ValueError(f"{label} must jump over group 15")
        if label == "Base jump 6":
            if landing != {1312, 1313} or triangle(b)[6] & 127 != 15 or 1327 not in triangle(1313)[3:6]:
                raise ValueError("Base jump 7 requires its own two-face landing and takeoff")
        if label == "Base jump 7" and (triangle(b)[6] & 127 != 15 or 185 not in landing):
            raise ValueError("Base jump 7 must cross a second span to climb 8")
        if label == "Gap jump":
            # No group-15 bridge here. Holding jumps at the high drop.
            # The optional low landing has only two walls. Chest 18
            # obstructs the far one even at the two observed X extremes.
            if (a, b) != (478, 511) or landing != set(range(479, 484)) or 509 not in triangle(483)[3:6]:
                raise ValueError("unexpected chest recess topology")
            far = arrive(509, next(case for case in cases if case[0] == 485), mid)
            pc = 0x7530
            code = bytes.fromhex(room["code"])
            if code[pc:pc+9:3] != b"\xaf"*3 or code[pc+9:pc+12] != b"\xd8\x26\x01":
                raise ValueError("missing Yellow Ring chest placement")
            chest = [room["workers"][18]["floats"][struct.unpack_from("<H", code, i+1)[0]]
                     for i in range(pc, pc+9, 3)]
            if (math.dist(chest, [4.47, 26.13, 76.80]) > .02 or
                    not 29.9 < far[2]-mid[2] < 30.1 or abs(far[1]-mid[1]) > .01 or
                    not all(opposite[2] < z < chest[2] < far[2] and
                            9.4 < math.hypot(x-chest[0], z-chest[2]) < 9.6
                            for x, z in ((7.1, 67.7), (4.7, 67.3)))):
                raise ValueError("unexpected Yellow Ring obstruction or upper jump profile")
        if label == "Return climb" and (a, b) != (480, 512):
            raise ValueError("return must climb the near wall")
        if label == "Passage jump":
            # The pit is 15 units wide. A fall leaves a 40-unit far wall.
            # Check both the recovery floor and the intended far platform.
            far = connected(466, False)
            arrive(525, next(case for case in cases if case[0] == 466), mid)
            if (action != "Hold" or 514 not in landing or 525 not in triangle(514)[3:6] or
                    not any(j in far for i in connected(525, True) for j in triangle(i)[3:6]) or
                    not 14 < center(525)[2]-center(b)[2] < 16 or
                    not 39 < center(514)[1]-center(466)[1] < 41):
                raise ValueError("unexpected passage jump profile")
        first, second = (point(k) for k in set(triangle(a)[:3]) & set(triangle(b)[:3]))
        x, y, z, dx, dz = map(float, re.findall(r"-?\d+\.\d+", row.split("{")[1]))
        if (math.dist((x, y, z), mid) > .011 or abs(math.hypot(dx, dz)-1) > .002 or
                (center(a)[0]-x)*dx + (center(a)[2]-z)*dz >= 0 or
                abs((second[0]-first[0])*dx + (second[2]-first[2])*dz) > .05):
            raise ValueError(f"{label} misses takeoff edge {a}/{b}")
    if set(stops) != {case[2] for case in cases}:
        raise ValueError("every route stop needs a replay")
    code = bytes.fromhex(room["code"])
    # Use actual script placements where available. Check XZ containment
    # and interpolated height so vertically overlapping floors cannot pass.
    starts = {}
    if name == "mtgz12":
        # Same-room progress can leave the actor at the preceding line or
        # walk destination. Check those starts as well as script placements.
        for face, local in ((490, 61), (528, 62), (292, 64), (1451, 65), (713, 66), (1093, 67), (988, 68)):
            ends = crossing(room, local)[1]
            starts[face] = [(a+b)/2 for a, b in zip(ends[:3], ends[3:])]
        starts[1255] = [38.98, 3.12, 97.27]
        starts[1271] = [90.66, 65.62, 96.16]
        # Shift+M rounded X 7.1 just beyond the boundary. Replay the exact
        # spoken values separately in C++ and use in-face samples here.
        # Round 22 Shift+M to one decimal. Check both sides of the random battle.
        starts[108] = [251.2, 765.9, 40.2]
        starts[179] = [258.6, 694.1, 75.6]
        starts[183] = [229.3, 688.6, 85.5]
        starts[113] = [224.3, 687.6, 85.8]
        starts[479] = [7.07, 27.08, 67.7]
        starts[481] = [4.7, 27.27, 67.3]
        for face, pc in ((596, 0x11f), (555, 0x39a), (549, 0x400), (473, 0x44f),
                         (267, 0x9c3), (293, 0xb50), (823, 0xfe0), (972, 0x111a)):
            if code[pc:pc+9:3] != b"\xaf"*3:
                raise ValueError(f"missing player coordinates at {pc:#x}")
            starts[face] = [room["workers"][0]["floats"][struct.unpack_from("<H", code, i+1)[0]]
                            for i in range(pc, pc+9, 3)]
    entrances = {"mtgz12": [(4, 3)], "mtgz14": [(52, 0), (577, 3)], "mtgz17": [(45, 0)]}
    for face, entry in entrances[name]:
        starts[face] = [room["entrances"][entry][k] for k in "xyz"]
    # A second rounded position on the same face from the round 24 slip.
    extra = [(183, (233.5, 689.4, 84.3))] if name == "mtgz12" else []
    for face, (x, y, z) in [*starts.items(), *extra]:
        a, b, c = (point(k) for k in triangle(face)[:3])
        det = (b[2]-c[2])*(a[0]-c[0]) + (c[0]-b[0])*(a[2]-c[2])
        u = ((b[2]-c[2])*(x-c[0]) + (c[0]-b[0])*(z-c[2])) / det
        v = ((c[2]-a[2])*(x-c[0]) + (a[0]-c[0])*(z-c[2])) / det
        delta = abs(y - (u*a[1] + v*b[1] + (1-u-v)*c[1]))
        tolerance = 2.5 if face == 4 else .5 if face in (292, 1451, 1093) else .03
        if name == "mtgz12" and face in (108, 113, 179, 183):
            tolerance = .08
        if min(u, v, 1-u-v) < -.003 or delta > tolerance:
            raise ValueError(f"placement no longer over face {face}")
    replays = [(case, starts.get(case[0], center(case[0]))) for case in cases] + arrivals
    if name == "mtgz12":
        replays.append(((113, 15, "Return to Base climb 9"), (211.2, 684.6, 84.4)))
        replays.extend(((face, 15, "Return to Base climb 9"), pos) for face, pos in extra)
    result = bytearray(struct.pack("<IIfI", faces, vertices, scale, len(replays)) + mesh)
    for (face, flags, label, *trigger), position in replays:
        action = stops[label]
        local, kind, line = 0, 0, [0.] * 6
        if trigger:
            local, = trigger
            kind, line = crossing(room, local)
        suffix = {"Hold": ". Hold Z on approach", "Release": ". Approach without holding Z"}.get(action, "")
        if label == "Gap jump" and face < 477:
            label, suffix = "Drop point", ". Hold Z with Up and Right to jump across. Release Z for the chest"
        elif label in ("Gap jump", "Return climb") and abs(position[2] - 50) < .4:
            suffix = ". Hold Z and move " + ("north" if label == "Gap jump" else "south")
        result.extend(struct.pack("<4HI9f96s", face, local, kind, action == "ExitLine", flags,
                                  *position, *line, (label+suffix).encode("ascii")))
        terrace = connected(face, False)
        result.extend(i in terrace for i in range(faces))
    with tempfile.TemporaryDirectory(dir=fixture.resolve(strict=True).parent) as directory:
        packet = Path(directory) / "mission.bin"
        packet.write_bytes(result)
        subprocess.run([str(fixture.resolve()), "--ruins", str(packet)], check=True, cwd=directory)


def crossing(room, local):
    worker = room["workers"][local]
    kind = worker["type"]
    pc = 0x2b9c if room["script"] == "mtgz1700" else worker["entries"][3 if kind == 5 else 0]
    code = bytes.fromhex(room["code"])
    if (kind != (5 if local >= 61 else 2) or code[pc+18:pc+21] != b"\xd8\x54\x00" or
            code[pc:pc+18:3] != b"\xaf"*6):
        raise ValueError(f"unrecognized crossing {local}")
    return kind, [worker["floats"][struct.unpack_from("<H", code, i+1)[0]] for i in range(pc, pc+18, 3)]

def replay(archive_path, fixture):
    archive = Vbf(archive_path)
    entries = {entry.name: entry for entry in archive.entries}

    def read(name):
        return archive.read(entries["ffx_ps2/ffx2/master/" + name])

    def script(name, length, count):
        event = parse_event(read(f"jppc/event/obj/mt/{name}/{name}.ebp"))
        if (event["script"], len(bytes.fromhex(event["code"])), len(event["workers"])) != (name, length, count):
            raise ValueError(f"unexpected script identity for {name}")
        return event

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

    event = script("mtgz1200", 96297, 107)
    interior = script("mtgz1400", 11916, 50)
    path = script("mtgz1700", 11433, 21)
    check_mission(read, event, interior, path, call, message, fixture)
    print(f"PASS Floating Ruins archive. {len(UPPER) + len(INTERIOR) + len(PATH)} authored landing cases.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("fixture", type=Path)
    args = parser.parse_args()
    replay(args.archive, args.fixture)
