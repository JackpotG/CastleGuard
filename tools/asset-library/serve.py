"""打开实时素材馆。只在本机可访问，只读取项目文件，关闭窗口即停止。"""
import argparse
import hashlib
import http.client
import mimetypes
import re
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit

from art import HERE
from live import LiveLibrary

ROOT = HERE.parents[1]
PORT = 8790
PREFIX = "[AssetLibrary]"
PLAIN = {".cpp", ".h", ".def", ".cjs", ".js", ".py", ".md", ".txt", ".csv", ".json", ".plist", ".swift", ".srt"}
TYPES = {".webp": "image/webp", ".ogg": "audio/ogg", ".wav": "audio/wav", ".m4a": "audio/mp4", ".flac": "audio/flac",
         ".icns": "image/icns", ".mov": "video/mp4", ".svg": "image/svg+xml", ".html": "text/html; charset=utf-8"}


def identity():
    """标明是哪个项目的哪版程序，避免接到别的项目或更新前启动的旧服务。"""
    sha = hashlib.sha1(str(ROOT).encode())
    for path in sorted(HERE.glob("*.py")):
        sha.update(path.read_bytes())
    return sha.hexdigest()[:16]


def content_type(name):
    suffix = Path(name).suffix.lower()
    if suffix in PLAIN:
        return "text/plain; charset=utf-8"
    return TYPES.get(suffix) or mimetypes.guess_type(name)[0] or "application/octet-stream"


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def do_GET(self):
        # 其他网站可能把自己的域名指到本机，只接受直接访问本机地址的请求。
        if self.headers.get("Host") not in self.server.hosts:
            self.send_error(403)
            return
        path = unquote(urlsplit(self.path).path)[1:]
        try:
            if path in ("", "index.html"):
                page = (HERE/"gallery.html").read_text("utf-8").replace("/*CATALOG*/", "null")
                self.reply(page.encode(), "text/html; charset=utf-8")
            elif path == "目录.json":
                self.catalog()
            else:
                self.asset(path)
        except (BrokenPipeError, ConnectionResetError):
            self.close_connection = True
        except (OSError, ValueError) as error:
            print(PREFIX, path, error, flush=True)
            self.send_error(500)

    do_HEAD = do_GET

    def catalog(self):
        tag, body = self.server.library.current()
        if self.headers.get("If-None-Match") == tag:
            self.reply(b"", None, 304, ETag=tag)
        else:
            self.reply(body, "application/json; charset=utf-8", ETag=tag)

    def asset(self, path):
        found = self.server.library.open(path)
        if found is None:
            self.send_error(404)
        elif isinstance(found, bytes):
            self.reply(found, content_type(path))
        else:
            self.stream(found, content_type(path))

    def stream(self, file, kind):
        """支持按段读取，音视频才能拖动进度。"""
        with file.open("rb") as f:
            size = f.seek(0, 2)
            start, stop, status, extra = 0, size, 200, {"Accept-Ranges": "bytes"}
            wanted = re.fullmatch(r"bytes=(\d*)-(\d*)", self.headers.get("Range", ""))
            if wanted and any(wanted.groups()):
                first, last = wanted.groups()
                start = int(first) if first else max(0, size - int(last))
                stop = min(size, int(last) + 1) if first and last else size
                if start >= stop:
                    self.reply(b"", None, 416, **{"Content-Range": f"bytes */{size}"})
                    return
                status = 206
                extra["Content-Range"] = f"bytes {start}-{stop-1}/{size}"
            self.head(kind, stop - start, status, extra)
            f.seek(start)
            left = 0 if self.command == "HEAD" else stop - start
            while left and (data := f.read(min(left, 262144))):
                self.wfile.write(data)
                left -= len(data)

    def reply(self, body, kind, status=200, **extra):
        self.head(kind, len(body), status, extra)
        if self.command != "HEAD":
            self.wfile.write(body)

    def head(self, kind, length, status, extra):
        self.send_response(status)
        if kind:
            self.send_header("Content-Type", kind)
        if status != 304:
            self.send_header("Content-Length", str(length))
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("X-Asset-Library", self.server.identity)
        self.send_header("Cache-Control", "no-cache")
        for name, value in extra.items():
            self.send_header(name, value)
        self.end_headers()

    def log_message(self, *_):
        pass


class Server(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self, port, library):
        super().__init__(("127.0.0.1", port), Handler)
        self.library = library
        self.identity = identity()
        self.hosts = {f"{h}:{self.server_port}" for h in ("127.0.0.1", "localhost")}


def running(port):
    """同一版素材馆已经打开时，直接复用。"""
    link = http.client.HTTPConnection("127.0.0.1", port, timeout=2)
    try:
        link.request("HEAD", "/")
        return link.getresponse().getheader("X-Asset-Library") == identity()
    except (OSError, http.client.HTTPException):
        return False
    finally:
        link.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=PORT, help="默认 %(default)s，被占用时自动换一个")
    parser.add_argument("--open", action="store_true", help="启动后用浏览器打开")
    parser.add_argument("--keep", action="store_true", help="给未提交的素材留底后退出，生成器覆盖文件前调用")
    args = parser.parse_args()
    library = LiveLibrary(ROOT)
    if args.keep:
        library.settle()
        print(PREFIX, "已留底，共", len(library.found.rows) + len(library.found.motions), "项")
        return
    if args.port and running(args.port):
        print(PREFIX, "素材馆已经打开")
        if args.open:
            webbrowser.open(f"http://127.0.0.1:{args.port}/")
        return
    try:
        server = Server(args.port, library)
    except OSError:
        server = Server(0, library)
    address = f"http://127.0.0.1:{server.server_port}/"
    print(PREFIX, "素材馆", address, "关闭此窗口即可停止", flush=True)
    if args.open:
        webbrowser.open(address)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
