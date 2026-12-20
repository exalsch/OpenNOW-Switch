import argparse
from pathlib import Path
import struct

ICON_SIZE = 256
ICON_BYTE_LIMIT = 128 * 1024


def jpeg_frame(data):
    """Returns the SOF marker, width, height and sampling factors of a JPEG."""
    if data[:2] != b"\xff\xd8":
        raise ValueError("NRO icon is not a JPEG")
    position = 2
    while position + 4 <= len(data):
        if data[position] != 0xFF:
            break
        marker = data[position + 1]
        if marker == 0xFF:
            position += 1
            continue
        length = struct.unpack_from(">H", data, position + 2)[0]
        # SOF0 to SOF15 without DHT (C4), JPG (C8) and DAC (CC).
        if 0xC0 <= marker <= 0xCF and marker not in (0xC4, 0xC8, 0xCC):
            segment = data[position + 4:position + 2 + length]
            if len(segment) < 6 or len(segment) < 6 + segment[5] * 3:
                break
            height, width, components = struct.unpack_from(">HHB", segment, 1)
            sampling = [divmod(segment[6 + index * 3 + 1], 16) for index in range(components)]
            return marker, width, height, sampling
        if marker == 0xDA or length < 2:
            break
        position += 2 + length
    raise ValueError("NRO icon has no readable JPEG frame header")


def verify_icon(icon, source):
    if not source.is_file():
        raise ValueError(f"Required NRO icon missing: {source}")
    if icon != source.read_bytes():
        raise ValueError(f"NRO icon missing or stale: {source}")
    if len(icon) >= ICON_BYTE_LIMIT:
        raise ValueError(f"NRO icon is too large: {len(icon)} bytes")
    marker, width, height, sampling = jpeg_frame(icon)
    if (width, height) != (ICON_SIZE, ICON_SIZE):
        raise ValueError(f"NRO icon is {width}x{height}, expected {ICON_SIZE}x{ICON_SIZE}")
    if marker != 0xC0:
        raise ValueError(f"NRO icon is not a baseline JPEG: SOF{marker - 0xC0}")
    if sampling != [(1, 1)] * 3:
        raise ValueError(f"NRO icon is not 4:4:4: {sampling}")
    print(f"PASS NRO icon: {len(icon)} bytes, {width}x{height}, baseline, 4:4:4")


def verify(nro_path, resources):
    data = nro_path.read_bytes()
    if data[0x10:0x14] != b"NRO0":
        raise ValueError("Not a Nintendo Switch NRO")
    executable_size = struct.unpack_from("<I", data, 0x18)[0]
    if data[executable_size:executable_size + 4] != b"ASET":
        raise ValueError("NRO has no asset header")
    icon_offset, icon_size = struct.unpack_from("<QQ", data, executable_size + 8)
    icon = data[executable_size + icon_offset:executable_size + icon_offset + icon_size]
    verify_icon(icon, resources / "icon" / "icon.jpg")
    offset, size = struct.unpack_from("<QQ", data, executable_size + 40)
    romfs = data[executable_size + offset:executable_size + offset + size]
    header = struct.unpack_from("<10Q", romfs)
    if header[0] != 80:
        raise ValueError("Unexpected RomFS header")
    directory_offset, directory_size = header[3:5]
    file_offset, file_size = header[7:9]
    directories = romfs[directory_offset:directory_offset + directory_size]
    files = romfs[file_offset:file_offset + file_size]

    def directory_path(entry):
        parent, _, _, _, _, length = struct.unpack_from("<6I", directories, entry)
        name = directories[entry + 24:entry + 24 + length].decode("utf-8")
        if entry == 0:
            return ""
        prefix = directory_path(parent)
        return f"{prefix}/{name}" if prefix else name

    entries = {}
    position = 0
    while position < len(files):
        parent, _, payload, length, _, name_length = struct.unpack_from("<IIQQII", files, position)
        name = files[position + 32:position + 32 + name_length].decode("utf-8")
        prefix = directory_path(parent)
        path = f"{prefix}/{name}" if prefix else name
        entries[path] = romfs[header[9] + payload:header[9] + payload + length]
        position += 32 + (name_length + 3) // 4 * 4

    expected = sorted((resources / "font").glob("*"))
    expected.append(resources / "img" / "opennow-logo-mark.png")
    expected.append(resources / "img" / "opennow-logo-mark-small.png")
    for asset in expected:
        if not asset.is_file():
            raise ValueError(f"Required bundled UI asset missing: {asset}")
        path = asset.relative_to(resources).as_posix()
        if entries.get(path) != asset.read_bytes():
            raise ValueError(f"NRO asset missing or stale: {path}")
        print(f"PASS embedded {path}: {len(entries[path])} bytes")
    print(f"PASS NRO executable and RomFS: {len(data)} bytes, {len(entries)} files")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Verify the final NRO contains exact bundled UI assets.")
    parser.add_argument("nro", type=Path)
    parser.add_argument("--resources", type=Path, default=Path("resources"))
    arguments = parser.parse_args()
    verify(arguments.nro, arguments.resources)
