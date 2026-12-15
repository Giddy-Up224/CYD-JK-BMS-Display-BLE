"""Packages a release from the PlatformIO builds of every board.

    pio run -e cyd -e fnk0104
    python tools/package_release.py 1.1.0 dist

Writes to the output folder the files to attach to the GitHub release:

    cyd-jk-bms-display-<ver>-cyd.bin      Cheap Yellow Display
    cyd-jk-bms-display-<ver>-fnk0104.bin  Freenove FNK0104
    SHA256SUMS.txt
    release-notes.md                      doc/releases/RELEASE.md, "{version}" filled in

Each .bin is the whole flash image (bootloader, partition table, app) in one
file, to write at offset 0x0 with esptool or a web flasher. The offsets and
the chip come from the build's flasher_args.json, so they follow
partitions.csv and the target (the ESP32's bootloader is at 0x1000, the
ESP32-S3's at 0x0).

Stops if a firmware's version isn't the one given (PROJECT_VER in
CMakeLists.txt), so a tag can't release the wrong build.
"""

import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / ".pio" / "build"
NOTES = ROOT / "doc" / "releases" / "RELEASE.md"
NAME = "cyd-jk-bms-display"
BOARDS = ["cyd", "fnk0104"]  # PlatformIO envs

# PlatformIO copies these build outputs to the env folder under its own names
PIO_NAMES = {"bootloader": "bootloader.bin", "partition-table": "partitions.bin", "app": "firmware.bin"}

# esp_app_desc_t follows the image header (24 bytes) and the first segment
# header (8): magic word, secure_version, reserved[2], then version[32]
APP_DESC = 24 + 8
APP_DESC_MAGIC = 0xABCD5432


def fail(message):
    sys.exit(f"package_release: {message}")


def firmware_version(path):
    data = path.read_bytes()
    magic, = struct.unpack_from("<I", data, APP_DESC)
    if data[0] != 0xE9 or magic != APP_DESC_MAGIC:
        fail(f"{path} is not an app image")
    return data[APP_DESC + 16:APP_DESC + 48].split(b"\0")[0].decode()


def merged_image(env, version):
    """The board's images placed at their flash offsets, gaps filled with 0xFF"""
    folder = BUILD / env
    args_file = folder / "flasher_args.json"
    if not args_file.is_file():
        fail(f"{args_file} is missing; run: pio run -e {env}")
    args = json.loads(args_file.read_text(encoding="utf-8"))
    parts = []
    for key, pio_name in PIO_NAMES.items():
        path = folder / pio_name
        if not path.is_file():
            fail(f"{path} is missing; run: pio run -e {env}")
        parts.append((int(args[key]["offset"], 16), path))
    found = firmware_version(folder / "firmware.bin")
    if found != version:
        fail(f"{env} firmware is version {found}, not {version} (PROJECT_VER in CMakeLists.txt)")

    image = bytearray()
    for offset, path in sorted(parts):
        if offset < len(image):
            fail(f"{env}: {path.name} at {offset:#x} overlaps the image before it")
        image += b"\xff" * (offset - len(image))
        image += path.read_bytes()
    return bytes(image), args["extra_esptool_args"]["chip"]


def main():
    if len(sys.argv) != 3:
        fail("usage: package_release.py <version, e.g. 1.1.0> <output folder>")
    version, out = sys.argv[1].removeprefix("v"), Path(sys.argv[2])
    if not NOTES.is_file() or not NOTES.read_text(encoding="utf-8").strip():
        fail(f"{NOTES} is missing or empty")

    out.mkdir(parents=True, exist_ok=True)
    files = []
    for env in BOARDS:
        image, chip = merged_image(env, version)
        path = out / f"{NAME}-{version}-{env}.bin"
        path.write_bytes(image)
        files.append(path)
        print(f"{env}: {chip}, {len(image)} bytes")

    sums = "".join(f"{hashlib.sha256(f.read_bytes()).hexdigest()} *{f.name}\n" for f in files)
    (out / "SHA256SUMS.txt").write_text(sums, encoding="utf-8", newline="\n")
    notes = NOTES.read_text(encoding="utf-8").replace("{version}", version)
    (out / "release-notes.md").write_text(notes, encoding="utf-8", newline="\n")
    for f in sorted(out.iterdir()):
        print(f"{f.stat().st_size:>9}  {f}")


if __name__ == "__main__":
    main()
