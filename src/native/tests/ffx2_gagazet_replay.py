"""Verify the installed script evidence for the FFX-2 mission HUD fixture."""
from pathlib import Path
import argparse
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u32
from ffx2_story_replay import check_story
from ffx2_optional_replay import activity_inputs, check_optional


def check_duty(read, call, message, rooms):
    offset, length = struct.unpack_from("<II", rooms, 8 * 88)
    if rooms[offset:offset + length].rstrip(b"\0") != b"guad0700":
        raise ValueError("unexpected room 88")
    raw = read("jppc/event/obj/gu/guad0700/guad0700.ebp")
    event = parse_event(raw)
    code = bytes.fromhex(event["code"])
    chunk = raw[u32(raw, 4):]
    if (event["script"], len(code), len(event["workers"]), event["workers"][0]["type"],
            u32(chunk, 0x38), u32(chunk, 0x20), u32(chunk, 0x30)) != (
            "guad0700", 49853, 20, 1, 0x88, 0xd2d4, 0xb34):
        raise ValueError("unexpected Duty Calls script identity")
    for local in (0, 8, 11):
        header = u32(chunk, 0x38 + local * 4)
        if u32(chunk, header + 0x14) != 0x4d0:
            raise ValueError(f"unexpected worker {local} variable table")
    for index, offset in ((14, 0x20), (15, 0x24), (17, 0x30)):
        if struct.unpack_from("<II", chunk, 0x4d0 + index * 8) != (0x5c000000 + offset, 1):
            raise ValueError(f"unexpected Duty Calls descriptor {index}")
    for pc, slot, index in ((0x936a, 1, 6), (0x1d78, 2, 3), (0x96c8, 3, 7),
                            (0x1db5, 5, 4), (0x1deb, 5, 5)):
        call(event, pc, 0x64, slot, index)
    controls, hud = message(event, 3), message(event, 7)
    if (len(controls), controls[3:5], controls[23:25], len(hud), hud[73:75], hud[102:104]) != (
            36, b"\x0b\x40", b"\x0b\x35", 109, b"\x12\x31", b"\x12\x30"):
        raise ValueError("unexpected Duty Calls controls or HUD tokens")
    # CALL 009e sets the two persistent numeric values at open and after
    # each of the nine input branches. Check the operand types, not text.
    for index, variable in enumerate((15, 14)):
        args = b"".join(struct.pack("<BH", 0xae, n) for n in (3, index, 0x2c))
        setter = args + struct.pack("<BHBH", 0x9f, variable, 0xd8, 0x9e)
        if code.count(setter) != 10:
            raise ValueError(f"unexpected score setter count for variable {variable}")
    for pc, spot in ((0x1e47, 5), (0x2aab, 6), (0x372d, 7), (0x43af, 8), (0x501b, 0),
                     (0x5c7b, 2), (0x68db, 3), (0x753b, 4), (0x8187, 1)):
        if code[pc-3:pc+3] != struct.pack("<BHBH", 0xae, spot, 0xa0, 17):
            raise ValueError(f"unexpected selection at {pc:#x}")
        call(event, pc + 60, 0x800f, spot + 1)
    for pc, variable, threshold in ((0x8dc9, 14, 15), (0x8e7a, 15, 32)):
        if code[pc:pc+7] != struct.pack("<BHBHB", 0x9f, variable, 0xae, threshold, 0x0e):
            raise ValueError(f"unexpected Duty Calls threshold at {pc:#x}")
    print("PASS: installed Duty Calls room, HUD, score setters, nine selections and results.")


def replay(path, fixture):
    read, call, message, rooms = activity_inputs(path)

    def script(name, length, count):
        event = parse_event(read(f"jppc/event/obj/mt/{name}/{name}.ebp"))
        if (event["script"], len(bytes.fromhex(event["code"])), len(event["workers"])) != (name, length, count):
            raise ValueError(f"unexpected script identity for {name}")
        return event

    check_duty(read, call, message, rooms)
    check_story(read, call, message, rooms)
    check_optional(read, call, message, rooms)
    event = script("mtgz1200", 96297, 107)
    for pc in (0x158e5, 0x15946):
        call(event, pc, 0x64, 4, 9)
    jump = message(event, 9)
    if len(jump) != 10 or jump[3:5] != b"\x0b\x36":
        raise ValueError("unexpected Floating Ruins jump prompt")
    interior = script("mtgz1400", 11916, 50)
    summit = script("mtgz1500", 9507, 18)
    for index, pc in enumerate((0x10f21, 0x10f64, 0x10fa7, 0x10fea), start=29):
        call(event, pc, 0x64, 1, index)
        if b"\x0b\x36" not in message(event, index):
            raise ValueError(f"missing action binding in tutorial {index}")
    call(event, 0xfb69, 0x262, 360, 0)
    for room, pc, start, index in ((event, 0xfb8a, 0xfbb4, 5), (event, 0xfbea, 0xfc02, 5),
                                   (interior, 0x13a9, 0x13c1, 3)):
        call(room, pc, 0x64, 3, index)
        call(room, start, 0x264, 4)
        if message(room, index) != bytes.fromhex("03 09 30 03 0a 88 12 e2"):
            raise ValueError(f"{room['script']} unexpected clock token")
    for room, load, show, flag, close in ((event, 0xeb37, 0xeb4c, 6, 0xeba6),
                                          (summit, 0x14d6, 0x14eb, 5, 0x14f7),
                                          (summit, 0x18b8, 0x18cd, 5, 0x18d9)):
        call(room, load, 0xdb, 718)
        call(room, show, 0x17a, flag)
        call(room, close, 0x17a, 8)
    call(summit, 0x24af, 0x11, 207, 1)
    for pc, index in ((0x1149a, 38), (0x11b36, 47), (0x1169b, 41)):
        call(event, pc, 0x64, 0, index)
        if message(event, index) != b"\x03":
            raise ValueError("unexpected blank Floating Ruins caption")
    print("PASS: Floating Ruins jump, countdown, mission banners and tutorial bindings.")
    subprocess.run([str(fixture.resolve()), "--missions"],check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, nargs="?")
    parser.add_argument("fixture", type=Path)
    args = parser.parse_args()
    if args.archive is None:
        finder = Path(__file__).resolve().parents[3] / "tools/find_game.ps1"
        game = subprocess.check_output(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass",
                                        "-File", str(finder)], text=True).strip()
        args.archive = Path(game) / "data/FFX2_Data.vbf"
    replay(args.archive, args.fixture)
