"""Check Mission Select against Steam data and feed its script and pages to the native fixture."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u32
from vbf import Vbf


def replay(game, fixture):
    exe = (game / "FFX-2.exe").read_bytes()
    if sha256(exe).hexdigest() != "6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69":
        raise ValueError("unexpected FFX-2.exe")
    archive = Vbf(game / "data/FFX2_Data.vbf")
    entries = {e.name: e for e in archive.entries}

    def read(name):
        return archive.read(entries["ffx_ps2/ffx2/master/" + name])

    raw = read("jppc/event/obj/mi/missionsel/missionsel.ebp")
    event = parse_event(raw)
    code = bytes.fromhex(event["code"])
    if (event["script"], len(code), len(event["workers"])) != ("missionsel", 185430, 34):
        raise ValueError("unexpected Mission Select script")
    if sha256(code).hexdigest() != "f83aaabb1fe7bad36084605b25436cd1f5fb1e12a5feb3c21990f9d305edbaa3":
        raise ValueError("Mission Select bytecode changed")

    def call(pc, opcode, *args):
        push = b"".join(struct.pack("<BH", kind, value) for kind, value in args)
        if code[pc - len(push):pc + 3] != push + struct.pack("<BH", 0xd8, opcode):
            raise ValueError(f"unexpected Mission Select CALL at {pc:#x}")

    call(0x108b, 0x801e, (0xae, 4))
    for row in range(15):
        call(0xe23 + 36 * row, 0x801d, (0xae, 11 + row), (0xae, row))
    for entry, row in enumerate((13, 0, 1, 9, 14, 10, 5, 12, 4, 11, 7, 6, 8, 3, 2), 2):
        start = event["workers"][27]["entries"][entry]
        call(start + 0x32, 0x8011, (0xae, 30 + row), (0x9f, 89), (0xae, 114 + 17 * row))
        call(start + 0x38, 0x800f, (0xae, 30 + row))
    for pc in (0x25ccc, 0x26712, 0x2713a):
        call(pc - 6, 0x801d, (0xae, 10), (0x9f, 75))
        call(pc, 0x801e, (0xae, 10))
    for variant, pc in enumerate((0x25950, 0x25992, 0x2580e, 0x25850, 0xa239, 0x2568c, 0x256ce, 0x256e6)):
        call(pc, 0x801d, (0xae, 29), (0xae, variant))
        call(pc + 6, 0x801e, (0xae, 29))
    call(0x27d5d, 0x801e, (0xae, 10))
    call(0x27cdf, 0x64, (0xae, 1), (0xae, 177))
    call(0x27ba3, 0x13b, (0xae, 4), (0xae, 266), (0xae, 0), (0xae, 1),
         (0xae, 256), (0xae, 224), (0xae, 4))
    call(0x27c92, 0x11, (0xae, 182), (0xae, 2))
    call(0xbb72, 0x10b, (0xae, 126), (0xae, 4))

    # Pin the inspected English image rows, choices, star meter and hotspot markers.
    prefix = "ffx-2_data/gamedata/ps3data/map_2d_ui_us/2d/hiku/hiku21/tex/d3d11/"
    names = [f"0_{11+i}_152_16_{i}" for i in range(15)]
    names += [f"0_29_160_64_{i}" for i in range(8)] + [f"0_45_308_24_{i}" for i in range(5)]
    names += [f"0_{30+i}_264_14_0" for i in range(15)] + ["0_51_172_30_0"]
    digest = sha256()
    for name in names:
        digest.update(archive.read(entries[prefix + name + ".dds.phyre"]))
    if digest.hexdigest() != "2bf80fe91ac1e0b8d028b216f28432a45b56ba45a7ff4ea4fd9d606110274dec":
        raise ValueError("Mission Select textures changed")

    bank = read("new_uspc/event/obj_ps3/mi/missionsel/missionsel.bin")
    chunk = u32(raw, 4)
    with tempfile.TemporaryDirectory(dir=fixture.resolve(strict=True).parent) as directory:
        packet = Path(directory) / "missionsel.bin"
        with packet.open("wb") as out:
            # Pinned .text has RVA 0x1000 and file offset 0x400.
            for rva in (0x335340, 0x3350a0, 0x313a30, 0x32a970):
                out.write(exe[rva - 0xc00:rva - 0xc00 + 16])
            out.write(raw[chunk:chunk + 0xd84])
            out.write(read("jppc/ffx2_encoding/ffx2sjistbl_us.bin"))
            for index in (97, 161, 162, 163, 164, 165, 177, 265, 266):
                packed = u32(bank, 8 * index)
                offset = (packed & 0xffff) | ((packed >> 4) & 0x30000)
                end = bank.index(0, offset, offset + 256)
                out.write(bank[offset:end + 1].ljust(256, b"\0"))
        subprocess.run([str(fixture.resolve()), str(packet)], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("--game", type=Path)
    args = parser.parse_args()
    if args.game is None:
        args.game = Path(subprocess.check_output(
            ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(ROOT / "tools/find_game.ps1")],
            text=True).strip())
    replay(args.game, args.fixture)
