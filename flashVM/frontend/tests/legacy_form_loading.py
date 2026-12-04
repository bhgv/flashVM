# Copyright (c) 2026 bhgv
"""EN: Assert legacy movie and variable request bytes and destination effects.
RU: Проверить байты запросов фильмов и переменных и обработку их ответов.
"""
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
import subprocess
import sys
import threading
from urllib.parse import parse_qsl, urlsplit

from async_loading import equal, get, when
from child_loading import global_call, method_call, push, swf
from data_object_loading import make
from movie_loader_class import fail, store
from unload_loading import require_undefined


def action(url, destination, flags):
    """EN: Build a GetURL2 action. RU: Собрать действие GetURL2."""
    return push(url, destination) + b"\x9a\x01\0" + bytes([flags])


def select(path):
    """EN: Set the active timeline target. RU: Установить активную цель кадра."""
    name = path.encode() + b"\0"
    return b"\x8b" + len(name).to_bytes(2, "little") + name


def destination():
    """EN: Publish a marker in the loaded SWF's first frame. RU: Выставить метку в первом кадре SWF."""
    return swf([get("this") + push("ready", "loaded film") + b"\x4f\x07"])


def sender():
    """EN: Dispatch relative requests and check their eventual destinations. RU: Отправить запросы и проверить цели."""
    first = store("msg", push("a b+é~!*-_.")) + store("count", push(42))
    first += store("truth", push(1, 1) + b"\x66")
    first += store("nil", b"\x96\x01\x00\x02") + store("unset", b"\x96\x01\x00\x03")
    first += make("plain", "Object") + make("collection", "Array", "first", "second")
    first += store("hidden", push("never"))
    first += push(0, 1, "hidden") + get("_root") + push(4, "ASSetPropFlags") + b"\x3d\x17"
    for depth, name in enumerate(("child", "other", "film", "empty"), 1):
        first += method_call("_root", "createEmptyMovieClip", name, depth)
    first += store("_root.child.msg", push("child: % ?")) + store("_root.film.msg", push("film receiver"))
    first += store("_root.other.msg", push("other receiver"))
    first += store("clipRef", get("_root.child"))
    first += action("movie.swf?orig=1#fragment", "_level7", 0x02)
    first += action("variables.txt?orig=1#fragment", "_level8", 0x82)
    first += action("both.txt", "_level9", 0xC2)
    first += action("explicit-get.txt?orig=1#fragment", "_level10", 0x81)
    first += action("default.txt", "_level11", 0x80)
    first += action("ordinary.txt", "other", 0xC2)
    first += select("child") + action("selected.txt", "_level12", 0x82) + select("")
    first += method_call("_root.child", "loadVariables", "receiver.txt", "POST")
    first += method_call("_root.film", "loadMovie", "receiver.swf", "POST")
    first += method_call("_root.empty", "loadVariables", "empty.txt", "POST")
    first += global_call("loadMovieNum", "facade.swf", 13, "POST")
    first += global_call("loadVariablesNum", "facade.txt", 14, "POST")
    first += push("POST") + get("_root.other") + push("object.txt", 3, "loadVariables") + b"\x3d\x17"
    first += store("msg", push("late change")) + store("poll", push(0))

    second = store("poll", get("poll") + push(1) + b"\x47")
    second += when(get("poll") + push(400) + b"\x67", fail("legacy form response timed out"))
    checks = [("_level7.ready", "loaded film"), ("_root.film.ready", "loaded film"),
              ("_level13.ready", "loaded film"), ("_level7.orig", "1"),
              ("_level8.answer", "variables.txt"), ("_level9.answer", "both.txt"),
              ("_level10.answer", "explicit-get.txt"), ("_level11.answer", "default.txt"),
              ("_level12.answer", "selected.txt"), ("_level14.answer", "facade.txt"),
              ("_root.other.answer", "object.txt"), ("_root.child.answer", "receiver.txt"),
              ("_root.empty.answer", "empty.txt")]
    ready = b"".join(equal(path, value) + (b"\x10" if index else b"")
                     for index, (path, value) in enumerate(checks))
    second += when(ready, b"\x07")
    return swf([first, second, b"\x81\x02\0\x01\0\x06"])


def root_sender():
    """EN: Queue one whole-root POST and reject continuation of old actions. RU: Поставить POST к корню и проверить замену."""
    first = store("word", push("root + post")) + global_call("loadMovieNum", "redirect-root", 0, "POST")
    return swf([first, fail("old root continued after POST")])


def run(player, mode, env):
    """EN: Run blocked and background HTTP with the same byte expectations. RU: Проверить ожидание и фоновые запросы HTTP."""
    records = []
    redirect_root = False

    class Handler(BaseHTTPRequestHandler):
        """EN: Capture legacy requests, then serve SWF and form responses. RU: Записать запросы и выдать SWF и формы."""

        def log_message(self, *_):
            """EN: Mute fixture logs. RU: Отключить обычный журнал."""

        def serve_fixture(self, data=None):
            """EN: Respond to a local test endpoint. RU: Ответить на запрос к тестовому серверу."""
            path = urlsplit(self.path).path.rsplit("/", 1)[-1]
            records.append((self.command, self.path, self.headers.get("Content-Type"), data))
            if path == "redirect-root" and redirect_root:
                self.send_response(307)
                self.send_header("Location", "root-destination.swf")
                self.send_header("Content-Length", "0")
                self.end_headers()
                return
            if path == "submit.swf":
                contents = sender()
            elif path == "root-submit.swf":
                contents = root_sender()
            elif path in ("redirect-root", "root-destination.swf"):
                contents = swf([require_undefined("word") + b"\x07"])
            elif path.endswith(".swf"):
                contents = destination()
            else:
                contents = ("answer=" + path).encode()
            self.send_response(200)
            self.send_header("Content-Length", str(len(contents)))
            self.end_headers()
            self.wfile.write(contents)

        def do_GET(self):
            """EN: Serve a request without a body. RU: Выдать ответ на запрос без тела."""
            self.serve_fixture()

        def do_POST(self):
            """EN: Read the exact submitted body before the response. RU: Прочитать тело перед ответом."""
            self.serve_fixture(self.rfile.read(int(self.headers["Content-Length"])))

    form_type = "application/x-www-form-urlencoded"
    fields = {"msg": "a b+é~!*-_.", "count": "42", "truth": "true", "nil": "null", "unset": "undefined",
              "plain": "[object Object]", "collection": "first,second", "clipRef": "_level0.child"}
    simple = {"selected.txt": b"msg=child%3A+%25+%3F", "receiver.txt": b"msg=child%3A+%25+%3F",
              "receiver.swf": b"msg=film+receiver"}
    posts = {"movie.swf", "variables.txt", "both.txt", "ordinary.txt", "facade.swf", "facade.txt", "object.txt"}
    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        origin = "http://127.0.0.1:%d/app/" % server.server_port
        command = [player, mode, "--loads", "16", "--frames", "500", "--fps", "1000", "--mute"]
        try:
            for options in ([], ["--background-loads"], ["--async-loads"]):
                records.clear()
                result = subprocess.run(command + options + [origin + "submit.swf"], env=env,
                                        capture_output=True, timeout=12)
                if result.returncode or len(records) != 14:
                    raise AssertionError((result.stdout, result.stderr, records))
                for method, path, content_type, data in records:
                    url = urlsplit(path)
                    name = url.path.rsplit("/", 1)[-1]
                    if url.fragment:
                        raise AssertionError(path)
                    if name in posts:
                        if method != "POST" or content_type != form_type or dict(parse_qsl(data.decode())) != fields:
                            raise AssertionError((path, method, content_type, data))
                        if b"msg=a+b%2B%C3%A9%7E%21%2A%2D%5F%2E" not in data:
                            raise AssertionError(data)
                    elif name in simple:
                        if method != "POST" or content_type != form_type or data != simple[name]:
                            raise AssertionError((path, method, content_type, data))
                    else:
                        if method != "GET" or content_type is not None or data is not None:
                            raise AssertionError((path, method, content_type, data))
                        wanted = dict(fields, orig="1") if name == "explicit-get.txt" else {}
                        if dict(parse_qsl(url.query)) != wanted:
                            raise AssertionError(path)
                records.clear()
                redirect_root = bool(options)
                redirects = ["--redirects", "2"] if redirect_root else []
                result = subprocess.run(command + options + redirects + [origin + "root-submit.swf"], env=env,
                                        capture_output=True, timeout=12)
                wanted = [("GET", "/app/root-submit.swf", None, None),
                          ("POST", "/app/redirect-root", form_type, b"word=root+%2B+post")]
                if redirect_root:
                    wanted.append(("POST", "/app/root-destination.swf", form_type, b"word=root+%2B+post"))
                if result.returncode or records != wanted:
                    raise AssertionError((result.stdout, result.stderr, records))
        finally:
            server.shutdown()


def main():
    """EN: Select the backend and test HTTP when available. RU: Выбрать режим VM и проверить HTTP, если он доступен."""
    player, mode = sys.argv[1:]
    metadata = subprocess.check_output([player, "--version"])
    if b"background_provider=no" in metadata or (mode == "--jit" and b"jit_backend=available" not in metadata):
        raise SystemExit(77)
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
    run(player, mode, env)


if __name__ == "__main__":
    main()
