#!/usr/bin/env python3
"""GPS data in photos: find it, and take it out without touching the picture.

Phone photos carry the place they were taken at. This repository is public, so
no photo may have it.

    python tools/photo_gps.py check              every image git tracks
    python tools/photo_gps.py check a.jpg b.png  these files
    python tools/photo_gps.py strip a.jpg        remove it (JPEG)

`strip` overwrites the whole EXIF block (place, date, camera, thumbnail) in
place and keeps only the orientation. The file keeps its length and nothing is
recompressed, so the byte offsets to a phone photo's HDR layer stay right.

`check` reads the EXIF of JPEG, PNG, WebP and HEIC, also of a picture embedded
in another one, and GPS properties in XMP. It never prints a coordinate.
Standard library only.
"""

import re
import struct
import subprocess
import sys
from pathlib import Path

IMAGES = (".jpg", ".jpeg", ".png", ".webp", ".heic", ".heif", ".avif", ".tif", ".tiff")
TAG_ORIENTATION = 0x0112
TAG_GPS_IFD = 0x8825
GPS_LATITUDE, GPS_LONGITUDE = 2, 4
# an EXIF block: "Exif" and two zeros (JPEG, HEIC, some WebP), a PNG eXIf chunk,
# a WebP EXIF chunk with its size; then the TIFF header
EXIF = re.compile(rb"(?:Exif\0\0|eXIf|EXIF.{4})(?=II\*\0|MM\0\*)", re.DOTALL)
XMP_GPS = re.compile(rb"exif:GPS(?:Latitude|Longitude)\b")


def read_ifd(tiff, offset, endian):
    """Tag -> its 4 value bytes; empty when the block is cut off."""
    if offset + 2 > len(tiff):
        return {}
    (count,) = struct.unpack_from(endian + "H", tiff, offset)
    tags = {}
    for pos in range(offset + 2, offset + 2 + 12 * count, 12):
        if pos + 12 > len(tiff):
            break
        (tag,) = struct.unpack_from(endian + "H", tiff, pos)
        tags[tag] = tiff[pos + 8 : pos + 12]
    return tags


def first_ifd(tiff):
    endian = "<" if tiff[:2] == b"II" else ">"
    if len(tiff) < 8:
        return endian, {}
    (offset,) = struct.unpack_from(endian + "I", tiff, 4)
    return endian, read_ifd(tiff, offset, endian)


def has_gps(tiff):
    endian, tags = first_ifd(tiff)
    if TAG_GPS_IFD not in tags:
        return False
    (offset,) = struct.unpack(endian + "I", tags[TAG_GPS_IFD])
    gps = read_ifd(tiff, offset, endian)
    return GPS_LATITUDE in gps or GPS_LONGITUDE in gps


def find_gps(data):
    """Where the file has GPS data: a list, empty when it has none."""
    found = ["EXIF" for m in EXIF.finditer(data) if has_gps(data[m.end() :])]
    # a TIFF file is the block itself
    if data[:4] in (b"II*\0", b"MM\0*") and has_gps(data):
        found.append("TIFF")
    if XMP_GPS.search(data):
        found.append("XMP")
    return found


def strip_jpeg(data):
    """The same JPEG with every EXIF block that has GPS data blanked."""
    out = bytearray(data)
    for match in EXIF.finditer(data):
        start = match.start()
        # FF E1, the length (which counts itself), "Exif" and two zeros
        if data[start - 4 : start - 2] != b"\xff\xe1" or not has_gps(data[match.end() :]):
            continue
        (length,) = struct.unpack_from(">H", data, start - 2)
        end = start - 2 + length
        endian, tags = first_ifd(data[match.end() : end])
        orientation = 1
        if TAG_ORIENTATION in tags:
            (orientation,) = struct.unpack(endian + "H", tags[TAG_ORIENTATION][:2])
        tiff = b"MM\0*" + struct.pack(">IHHHIHHI", 8, 1, TAG_ORIENTATION, 3, 1, orientation, 0, 0)
        out[match.end() : end] = tiff.ljust(end - match.end(), b"\0")
    return bytes(out)


def tracked_images():
    names = subprocess.run(["git", "ls-files", "-z"], check=True, capture_output=True).stdout
    return [n for n in names.decode("utf-8").split("\0") if n.lower().endswith(IMAGES)]


def main(args):
    if not args or args[0] not in ("check", "strip") or (args[0] == "strip" and len(args) < 2):
        print(__doc__)
        return 2
    files = args[1:] or tracked_images()
    failed = 0
    for name in files:
        path = Path(name)
        data = path.read_bytes()
        found = find_gps(data)
        if args[0] == "strip" and found and data[:2] == b"\xff\xd8":
            data = strip_jpeg(data)
            path.write_bytes(data)
            found = find_gps(data)
            if not found:
                print(f"stripped: {name}")
        if found:
            failed += 1
            print(f"GPS data ({', '.join(found)}): {name}")
    if failed:
        print(
            f"\n{failed} of {len(files)} images have GPS data. For a JPEG run\n"
            "    python tools/photo_gps.py strip <file>\n"
            "and commit the result; export other formats again without the location."
        )
        return 1
    print(f"OK, no GPS data in {len(files)} images")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
