"""从图页无损裁出一张 PNG。只用标准库，半透明像素与原图逐字节相同。"""
import functools
import struct
import zlib

CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
SIGNATURE = b"\x89PNG\r\n\x1a\n"


def check(rect, size):
    x, y, w, h = rect
    if min(x, y) < 0 or min(w, h) <= 0 or x + w > size[0] or y + h > size[1]:
        raise ValueError(f"裁切越界 {rect} / {size}")


@functools.lru_cache(maxsize=6)
def decode(path, _stamp):
    """返回文件头、需保留的色表和还原后的像素行。_stamp 变化时重新读取。"""
    data = path.read_bytes()
    if data[:8] != SIGNATURE:
        raise ValueError(f"不是 PNG {path.name}")
    at, body, keep = 8, [], []
    while at < len(data):
        length, name = struct.unpack(">I4s", data[at:at + 8])
        chunk = data[at + 8:at + 8 + length]
        if name == b"IHDR":
            head = struct.unpack(">IIBBBBB", chunk)
        elif name == b"IDAT":
            body.append(chunk)
        elif name in (b"PLTE", b"tRNS", b"gAMA", b"sRGB", b"iCCP", b"cHRM"):
            keep.append((name, chunk))
        at += length + 12
    width, height, depth, kind, _, _, interlace = head
    if depth != 8 or interlace:
        raise ValueError(f"只支持 8 位非隔行 PNG {path.name}")
    step = CHANNELS[kind]
    raw = zlib.decompress(b"".join(body))
    stride = width * step
    rows, above = [], bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        row = bytearray(raw[start + 1:start + 1 + stride])
        restore(raw[start], row, above, step)
        rows.append(row)
        above = row
    return head, keep, rows


def restore(kind, row, above, step):
    if kind == 1:
        for i in range(step, len(row)):
            row[i] = row[i] + row[i - step] & 255
    elif kind == 2:
        for i, up in enumerate(above):
            row[i] = row[i] + up & 255
    elif kind == 3:
        for i, up in enumerate(above):
            left = row[i - step] if i >= step else 0
            row[i] = row[i] + (left + up >> 1) & 255
    elif kind == 4:
        for i, up in enumerate(above):
            left, corner = (row[i - step], above[i - step]) if i >= step else (0, 0)
            guess = left + up - corner
            a, b, c = abs(guess - left), abs(guess - up), abs(guess - corner)
            row[i] = row[i] + (left if a <= b and a <= c else up if b <= c else corner) & 255


def crop(path, rect):
    head, keep, rows = decode(path, path.stat().st_mtime_ns)
    check(rect, head[:2])
    x, y, w, h = rect
    step = CHANNELS[head[3]]
    body = b"".join(b"\0" + bytes(row[x * step:(x + w) * step]) for row in rows[y:y + h])
    parts = [(b"IHDR", struct.pack(">IIBBBBB", w, h, *head[2:])), *keep, (b"IDAT", zlib.compress(body, 9)), (b"IEND", b"")]
    return SIGNATURE + b"".join(
        struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data)) for name, data in parts)
