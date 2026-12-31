"""Replay the Steam opening dock routes through the built FFX-2 navigation fixture."""
import argparse
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u16, u32
from vbf import Vbf


def replay(archive_path, fixture):
    archive = Vbf(archive_path)
    entries = {entry.name: entry for entry in archive.entries}
    base = "ffx_ps2/ffx2/master/jppc"
    with tempfile.TemporaryDirectory(dir=fixture.resolve(strict=True).parent) as directory:
        packet = Path(directory) / "dock.bin"
        for dock, local in [(1, 14), (2, 23), (3, 28)]:
            stem = f"open0{dock}00"
            event = parse_event(archive.read(entries[f"{base}/event/obj/op/{stem}/{stem}.ebp"]))
            worker = event["workers"][local]
            code = bytes.fromhex(event["code"])
            pc = worker["entries"][0]
            # Six constant float operands to the event's native line setter.
            assert worker["type"] == 5 and code[pc + 18:pc + 21] == bytes.fromhex("d85400")
            assert all(code[pc + i] == 0xaf for i in range(0, 18, 3))
            line = [worker["floats"][u16(code, pc + i + 1)] for i in range(0, 18, 3)]
            floor = archive.read(entries[f"{base}/map/lchb/lchb0{dock}/bin/mapout.vpa"])
            root = u32(floor, 0x18)
            scale = struct.unpack_from("<f", floor, root + 0xc)[0] / 10
            data = root + u32(floor, root + 0x1c)
            faces, vertices = u16(floor, data + 8), u16(floor, root + 0xa)
            tri, vert = root + u32(floor, data + 0xc), root + u32(floor, root + 0x18)
            assert 0 < faces <= 32767 and 0 < vertices <= 32767
            assert tri + 16 * faces <= len(floor) and vert + 8 * vertices <= len(floor)
            # The opening transition into each dock requests entrance zero.
            player = [event["entrances"][0][axis] for axis in ("x", "y", "z")]
            packet.write_bytes(struct.pack("<III10f", dock, faces, vertices, scale, *player, *line)
                               + floor[tri:tri + 16 * faces] + floor[vert:vert + 8 * vertices])
            subprocess.run([str(fixture.resolve()), str(packet)], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("fixture", type=Path)
    args = parser.parse_args()
    replay(args.archive, args.fixture)
