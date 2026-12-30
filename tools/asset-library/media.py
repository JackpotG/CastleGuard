"""只读文件头取得尺寸、时长和格式信息，不依赖第三方库。读不出的字段留空，资源照常收录。"""
import struct
from pathlib import Path

IMAGES = {".png", ".jpg", ".jpeg", ".webp", ".gif", ".icns"}
AUDIO = {".ogg", ".mp3", ".wav", ".m4a", ".flac"}
VIDEO = {".mp4", ".webm", ".mov"}
AV = AUDIO | VIDEO


def probe(path):
    reader = READERS.get(Path(path).suffix.lower())
    if not reader:
        return {}
    try:
        with open(path, "rb") as f:
            return reader(f)
    except (OSError, ValueError, IndexError, ZeroDivisionError, struct.error):
        return {}


def read_png(f):
    head = f.read(24)
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        return {}
    return {"size": list(struct.unpack(">II", head[16:24]))}


def read_gif(f):
    head = f.read(10)
    return {"size": list(struct.unpack("<HH", head[6:10]))} if head[:3] == b"GIF" else {}


def read_jpeg(f):
    if f.read(2) != b"\xff\xd8":
        return {}
    while True:
        mark, kind, length = struct.unpack(">BBH", f.read(4))
        if mark != 255:
            return {}
        # C4、C8、CC 是码表和扩展段，其余 C0 到 CF 才带宽高。
        if 0xC0 <= kind <= 0xCF and kind not in (0xC4, 0xC8, 0xCC):
            _, height, width = struct.unpack(">BHH", f.read(5))
            return {"size": [width, height]}
        f.seek(length - 2, 1)


def riff_chunks(f, form):
    head = f.read(12)
    if head[:4] != b"RIFF" or head[8:] != form:
        return
    while len(head := f.read(8)) == 8:
        name, length = struct.unpack("<4sI", head)
        start = f.tell()
        yield name, length
        f.seek(start + length + length % 2)


def read_webp(f):
    info = {}
    frames = 0
    for name, _ in riff_chunks(f, b"WEBP"):
        if name == b"ANMF":
            frames += 1
        elif name == b"VP8X":
            b = f.read(10)
            info["size"] = [1 + int.from_bytes(b[4:7], "little"), 1 + int.from_bytes(b[7:10], "little")]
        elif name == b"VP8 " and "size" not in info:
            w, h = struct.unpack("<HH", f.read(10)[6:])
            info["size"] = [w & 0x3FFF, h & 0x3FFF]
        elif name == b"VP8L" and "size" not in info:
            bits = int.from_bytes(f.read(5)[1:], "little")
            info["size"] = [1 + (bits & 0x3FFF), 1 + (bits >> 14 & 0x3FFF)]
    if frames > 1:
        info["frames"] = frames
    return info


def read_wav(f):
    info = {}
    for name, length in riff_chunks(f, b"WAVE"):
        if name == b"fmt ":
            _, channels, rate, speed, _, bits = struct.unpack("<HHIIHH", f.read(16))
            info = {"rate": rate, "channels": channels, "bits": bits}
        elif name == b"data" and info:
            info["seconds"] = round(length / speed, 4)
    return info


def read_ogg(f):
    head = f.read(128)
    if b"OpusHead" in head:
        channels, rate = head[head.index(b"OpusHead") + 9], 48000
    else:
        at = head.index(b"\x01vorbis") + 11
        channels, rate = struct.unpack("<BI", head[at:at + 5])
    # 最后一页的位置记录了总采样数。
    f.seek(0, 2)
    f.seek(max(0, f.tell() - 70000))
    tail = f.read()
    at = tail.rindex(b"OggS")
    samples = struct.unpack("<q", tail[at + 6:at + 14])[0]
    return {"seconds": round(samples / rate, 4), "rate": rate, "channels": channels}


def boxes(f, end):
    while f.tell() + 8 <= end:
        start = f.tell()
        length, name = struct.unpack(">I4s", f.read(8))
        if length == 1:
            length = struct.unpack(">Q", f.read(8))[0]
        elif length == 0:
            length = end - start
        if length < 8:
            return
        yield name, start + length
        f.seek(start + length)


def read_mp4(f):
    info = {}
    f.seek(0, 2)
    end = f.tell()
    f.seek(0)
    for name, stop in boxes(f, end):
        if name != b"moov":
            continue
        for name, stop in boxes(f, stop):
            if name == b"mvhd":
                long = f.read(4)[0]
                f.seek(16 if long else 8, 1)
                scale, length = struct.unpack(">IQ" if long else ">II", f.read(12 if long else 8))
                info["seconds"] = round(length / scale, 4)
            elif name == b"trak":
                for part, tail in boxes(f, stop):
                    if part == b"tkhd":
                        f.seek(tail - 8)
                        w, h = struct.unpack(">II", f.read(8))
                        if w and h:
                            info["size"] = [w >> 16, h >> 16]
    return info


READERS = {".png": read_png, ".gif": read_gif, ".jpg": read_jpeg, ".jpeg": read_jpeg, ".webp": read_webp,
           ".wav": read_wav, ".ogg": read_ogg, ".mp4": read_mp4, ".mov": read_mp4, ".m4a": read_mp4}
