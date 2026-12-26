# Copyright (c) 2026 bhgv
"""EN: Drive the native file chooser and verify FileReference HTTP on loopback.
RU: Проверить диалог и HTTP-передачи FileReference по loopback.
"""
from email import policy
from email.parser import BytesParser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time

from async_loading import equal, get, when
from child_loading import push, require, swf
from data_object_loading import make
from movie_loader_class import fail, handler, invoke, store
from native_file_chooser import Display, chooser_env, check_no_gtk


def require_call(expression):
    """EN: Require a truthy request result. RU: Проверить согласие на запрос."""
    return when(expression + b"\x12", fail("file request failed"))


def movie(kind, endpoint):
    """EN: Build a transfer SWF with independent event-lifecycle assertions. RU: Собрать SWF с проверками событий передачи."""
    download = kind in ("download", "conflict")
    multiple = kind == "list"
    first = store("_root.ref", push(0) + get("flash") + push("net") + b"\x4e" +
                  push("FileReferenceList" if multiple else "FileReference") + b"\x53")
    first += make("_root.watcher", "Object")
    first += store("_root.events", push(0)) + store("_root.done", push(0))
    report = make("_root.report", "LoadVars") + store("_root.report.result", push(kind))
    report += invoke("_root.report", "sendAndLoad", push("/result"), get("_root.report"), push("POST")) + b"\x17\x07"
    error = fail("unexpected transfer event")
    count = 2 if multiple or kind == "repeat" else 1
    completed = require("_root.events", 2) + store("_root.events", push(0))
    completed += store("_root.done", get("_root.done") + push(1) + b"\x47")
    if kind == "repeat":
        # EN: Repeat an upload on the same live selection without input.
        # RU: Повторить отправку того же выбранного файла без ввода.
        completed += when(equal("_root.done", 1),
                          require_call(invoke("_root.ref", "upload", push(endpoint + "/submit"))))
    completed += when(equal("_root.done", count), report)
    first += handler("_root.watcher", "onOpen", (), require("_root.events", 0) + store("_root.events", push(1)))
    first += handler("_root.watcher", "onProgress", (), store("_root.events", push(2)))
    first += handler("_root.watcher", "onComplete", (), error if kind == "conflict" else completed)
    first += handler("_root.watcher", "onIOError", (), report if kind == "conflict" else error)
    first += handler("_root.watcher", "onHTTPError", (), error)
    first += handler("_root.watcher", "onCancel", (), error)
    first += invoke("_root.ref", "addListener", get("_root.watcher")) + b"\x17"
    if not download:
        select = require("_root.ref.fileList.length", count) if multiple else b""
        for index in range(count if multiple else 1):
            owner = "_root.ref.fileList." + str(index) if multiple else "_root.ref"
            if multiple:
                select += invoke(owner, "addListener", get("_root.watcher")) + b"\x17"
            select += require_call(invoke(owner, "upload", push(endpoint + "/submit")))
        first += handler("_root.watcher", "onSelect", (), select)
        open_request = invoke("_root.ref", "browse")
    else:
        open_request = invoke("_root.ref", "download", push(endpoint + "/download"), push("download.bin"))
    first += require_call(open_request) + b"\x07"
    return swf([first])


def multipart(content_type, body):
    """EN: Parse the actual multipart request received by the fixture. RU: Разобрать принятый запрос multipart."""
    message = BytesParser(policy=policy.default).parsebytes(b"Content-Type: " + content_type.encode() + b"\r\n\r\n" + body)
    if not message.is_multipart():
        raise AssertionError(content_type)
    return {part.get_param("name", header="Content-Disposition"): (part.get_filename(), part.get_payload(decode=True))
            for part in message.iter_parts()}


def run(player, mode, display, folder, kind):
    """EN: Exercise one native transfer and check exact protocol and destinations. RU: Проверить один обмен и его результат."""
    received = threading.Event()
    uploads = []
    downloads = []
    folder.mkdir()
    source = folder / "sample.txt"
    source.write_bytes(b"auth\0file\xff")
    peer = folder / "other.txt"
    if kind == "list":
        peer.write_bytes(b"second\r\nfile")
    target = folder / "download.bin"
    contents = b"binary\0download\xff" * 32768

    class Handler(BaseHTTPRequestHandler):
        """EN: Serve a local SWF and record explicit transfer bytes. RU: Выдать SWF и записать байты передачи."""

        def log_message(self, *_):
            """EN: Mute standard HTTP logging. RU: Отключить обычный журнал HTTP."""

        def reply(self, body=b""):
            """EN: Deliver one complete deterministic body. RU: Выдать одно полное тело ответа."""
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            """EN: Respond to loading or downloading. RU: Ответить на загрузку SWF или скачивание файла."""
            if self.path == "/movie.swf":
                self.reply(media)
            elif self.path == "/download":
                downloads.append((self.server.server_port, self.path))
                if kind == "conflict":
                    target.write_bytes(b"another owner")
                self.reply(contents)
            else:
                self.send_error(404)

        def do_POST(self):
            """EN: Capture an upload or the script's completion certificate. RU: Принять отправленный файл или отметку SWF."""
            data = self.rfile.read(int(self.headers["Content-Length"]))
            if self.path == "/submit":
                uploads.append((self.server.server_port, multipart(self.headers["Content-Type"], data)))
            elif self.path == "/result" and data == ("result=" + kind).encode():
                received.set()
            self.reply()

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server, \
            ThreadingHTTPServer(("127.0.0.1", 0), Handler) as destination:
        # EN: Two real origins. Use absolute target for single upload/download
        # and a relative URL for the list and collision test.
        # RU: Два разных источника. Абсолютный адрес для одного файла, относительный
        # для списка и проверки гонки создания файла.
        endpoint = "http://127.0.0.1:%d" % destination.server_port if kind in ("single", "download", "repeat") else ""
        media = movie(kind, endpoint)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        threading.Thread(target=destination.serve_forever, daemon=True).start()
        env = dict(os.environ, SDL_VIDEODRIVER="x11", SDL_RENDER_DRIVER="software", GTK_USE_PORTAL="0",
                   GSETTINGS_BACKEND="memory", FLASHVM_DIALOG_STATS="1",
                   NO_PROXY="127.0.0.1",
                   HOME=str(folder), XDG_DATA_HOME=str(folder / ".data"), XDG_CONFIG_HOME=str(folder / ".config"))
        if kind == "list":
            settings = folder / ".config" / "glib-2.0" / "settings" / "keyfile"
            settings.parent.mkdir(parents=True)
            settings.write_text("[org/gtk/settings/file-chooser]\nstartup-mode='cwd'\n")
            env["GSETTINGS_BACKEND"] = "keyfile"
        url = "http://127.0.0.1:%d/movie.swf" % server.server_port
        chooser_env(env)
        child = subprocess.Popen([player, mode, "--loads", "2", "--mute", url], env=env, cwd=folder,
                                 stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        try:
            if kind in ("single", "list", "repeat"):
                chooser = display.find(b"FlashVM: Select")
                check_no_gtk(child)
                if kind == "list":
                    time.sleep(0.85)
                    display.click(chooser, 260, 100)
                    display.shortcut(chooser, "Control_L", "a")
                    display.finish(False)
                else:
                    display.choose(chooser, source)
            else:
                chooser = display.find(b"FlashVM: Save a download")
                check_no_gtk(child)
                display.confirm(chooser)
                if not received.wait(1.5) and display.visible(chooser, False):
                    display.finish(False)
            if not received.wait(8):
                raise AssertionError(("transfer did not finish", kind, len(uploads), downloads))
            if kind in ("single", "list", "repeat"):
                paths = [source, peer] if kind == "list" else [source]
                expected = {p.name: p.read_bytes() for p in paths}
                actual = {}
                for port, request in uploads:
                    if port != (destination.server_port if endpoint else server.server_port):
                        raise AssertionError("upload reached the wrong origin")
                    name, body = request["Filedata"]
                    if request != {"Filedata": (name, body), "Filename": (None, name.encode()),
                                   "Upload": (None, b"Submit Query")}:
                        raise AssertionError(request)
                    actual[name] = body
                if actual != expected or len(uploads) != (2 if kind == "repeat" else len(paths)):
                    raise AssertionError(actual)
            elif downloads != [(destination.server_port if endpoint else server.server_port, "/download")] or not target.exists() or target.read_bytes() != (
                b"another owner" if kind == "conflict" else contents
            ):
                raise AssertionError((downloads, target, list(folder.iterdir())))
        finally:
            child.terminate()
            out, errors = child.communicate(timeout=5)
            if errors or out:
                print((errors + out).decode(errors="replace"), file=sys.stderr, end="")
            server.shutdown()
            destination.shutdown()


def main():
    """EN: Use the isolated X11 input test display. RU: Использовать изолированный тестовый дисплей X11."""
    if not os.environ.get("FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"):
        raise SystemExit(77)
    os.environ["DISPLAY"] = os.environ["FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"]
    player, mode = sys.argv[1:]
    player = str(Path(player).resolve())
    if mode == "--jit" and b"jit_backend=available" not in subprocess.check_output([player, "--version"]):
        raise SystemExit(77)
    display = Display()
    try:
        with tempfile.TemporaryDirectory(prefix="filetransfer") as folder:
            for kind in ("single", "download", "conflict", "list", "repeat"):
                run(player, mode, display, Path(folder) / kind, kind)
    finally:
        display.x.XCloseDisplay(display.handle)


if __name__ == "__main__":
    main()
