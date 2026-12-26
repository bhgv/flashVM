# Copyright (c) 2026 bhgv
"""EN: Drive the real SWF or GTK chooser with X11 input on an isolated test display.
RU: Проверить настоящий диалог SWF или GTK через события X11 на отдельном тестовом дисплее.
"""
import ctypes as c
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time

from async_loading import get, when
from child_loading import push, require, swf
from data_object_loading import make
from movie_loader_class import fail, handler, invoke, store


def chooser_env(env):
    """Select the adapter; default really removes the variable.
    Выбрать адаптер; default действительно удаляет переменную.
    """
    mode = os.environ.get("FLASHVM_TEST_CHOOSER", "default")
    if mode == "default":
        env.pop("FLASHVM_FILE_CHOOSER", None)
    else:
        env["FLASHVM_FILE_CHOOSER"] = mode
    return env


def is_swf_chooser():
    """Identify both default and explicit SWF tests. / Распознать оба режима SWF."""
    return os.environ.get("FLASHVM_TEST_CHOOSER", "default") in ("default", "swf")


def check_no_gtk(process):
    """Inspect loaded libraries in the running process, not merely its link command.
    Проверить загруженные библиотеки работающего процесса, а не только линковку.
    """
    if is_swf_chooser():
        maps = Path("/proc") / str(process.pid) / "maps"
        loaded = maps.read_text()
        if "libgtk-3.so" in loaded or "libgdk-3.so" in loaded:
            raise RuntimeError("SWF dialog loaded GTK/GDK")


def movie(multiple, cancel):
    """EN: Build a SWF which requires real input and checks its chooser callback.
    RU: Собрать SWF с проверками действия пользователя и ответа диалога.
    """
    klass = "FileReferenceList" if multiple else "FileReference"
    first = store("_root.ref", push(0) + get("flash") + push("net") + b"\x4e" + push(klass) + b"\x53")
    first += when(get("_root.ref") + b"\x44" + push("object") + b"\x66\x12", fail("missing FileReference instance"))
    first += make("_root.listener", "Object")
    first += when(invoke("_root.ref", "browse"), fail("browse without a gesture was accepted"))
    result = make("_root.report", "LoadVars") + store("_root.report.result", push("passed"))
    result += invoke("_root.report", "sendAndLoad", push("/result"), get("_root.report"), push("POST")) + b"\x17"
    result += b"\x07"
    error = fail("unexpected native file chooser outcome")
    selected = b""
    value = "_root.ref"
    if multiple:
        value += ".fileList.0"
        selected += require("_root.ref.fileList.length", 1)
    selected += require(value + ".name", "sample.txt") + require(value + ".type", ".txt")
    selected += require(value + ".size", 9)
    first += handler("_root.listener", "onSelect", (), (error if cancel else selected + result))
    first += handler("_root.listener", "onCancel", (), (result if cancel else error))
    first += handler("_root.listener", "onIOError", (), error)
    first += invoke("_root.ref", "addListener", get("_root.listener")) + b"\x17"
    first += make("_root.mouseEvents", "Object")
    first += make("_root.filter", "Object")
    first += store("_root.filter.description", push("Text files")) + store("_root.filter.extension", push("*.txt"))
    first += store("_root.browsePlan", get("_root.filter") + push(1) + b"\x42")
    start = when(invoke("_root.ref", "browse", get("_root.browsePlan")) + b"\x12", fail("gesture rejected"))
    first += handler("_root.mouseEvents", "onMouseDown", (), start)
    first += invoke("Mouse", "addListener", get("_root.mouseEvents")) + b"\x17\x07"
    return swf([first])


class Display:
    """EN: Send native XTest input on a dedicated display. RU: Посылать события XTest на отдельном дисплее."""

    def __init__(self):
        """EN: Connect to the test X server and declare the used ABI. RU: Подключиться к тестовому X-серверу."""
        self.x = c.CDLL("libX11.so.6")
        self.xt = c.CDLL("libXtst.so.6")
        ptr, window, integer = c.c_void_p, c.c_ulong, c.c_int
        self.x.XOpenDisplay.argtypes = [c.c_char_p]
        self.x.XOpenDisplay.restype = ptr
        self.handle = self.x.XOpenDisplay(None)
        if not self.handle:
            raise RuntimeError("could not connect to test display")
        self.x.XDefaultRootWindow.argtypes = [ptr]
        self.x.XDefaultRootWindow.restype = window
        self.x.XQueryTree.argtypes = [ptr, window, c.POINTER(window), c.POINTER(window),
                                     c.POINTER(c.POINTER(window)), c.POINTER(c.c_uint)]
        self.x.XFetchName.argtypes = [ptr, window, c.POINTER(c.c_char_p)]
        self.x.XInternAtom.argtypes = [ptr, c.c_char_p, integer]
        self.x.XInternAtom.restype = window
        self.x.XGetWindowProperty.argtypes = [ptr, window, window, c.c_long, c.c_long, integer, window,
                                              c.POINTER(window), c.POINTER(integer), c.POINTER(window),
                                              c.POINTER(window), c.POINTER(ptr)]
        self.x.XFree.argtypes = [ptr]
        self.x.XSetInputFocus.argtypes = [ptr, window, integer, c.c_ulong]
        self.x.XWarpPointer.argtypes = [ptr, window, window, integer, integer, c.c_uint, c.c_uint, integer, integer]
        self.x.XStringToKeysym.argtypes = [c.c_char_p]
        self.x.XStringToKeysym.restype = c.c_ulong
        self.x.XKeysymToKeycode.argtypes = [ptr, c.c_ulong]
        self.x.XKeysymToKeycode.restype = c.c_ubyte
        self.x.XSync.argtypes = [ptr, integer]
        self.x.XCloseDisplay.argtypes = [ptr]
        self.x.XGetWindowAttributes.argtypes = [ptr, window, ptr]
        handler = c.CFUNCTYPE(integer, ptr, ptr)
        self.ignore_closed_windows = handler(lambda *_: 0)
        self.x.XSetErrorHandler.argtypes = [handler]
        self.x.XSetErrorHandler.restype = ptr
        self.x.XSetErrorHandler(self.ignore_closed_windows)
        self.xt.XTestFakeKeyEvent.argtypes = [ptr, c.c_uint, integer, c.c_ulong]
        self.xt.XTestFakeButtonEvent.argtypes = [ptr, c.c_uint, integer, c.c_ulong]

    def property(self, window, key):
        """EN: Read one bounded X11 window property. RU: Прочитать свойство окна X11 в заданных пределах."""
        prop = self.x.XInternAtom(self.handle, key, 0)
        kind, length, after = c.c_ulong(), c.c_ulong(), c.c_ulong()
        width, data = c.c_int(), c.c_void_p()
        ok = self.x.XGetWindowProperty(self.handle, window, prop, 0, 256, 0, 0, c.byref(kind), c.byref(width),
                                       c.byref(length), c.byref(after), c.byref(data)) == 0
        if not ok or not data.value:
            return None
        try:
            if width.value == 8:
                return c.string_at(data, length.value)
            if width.value == 32 and length.value == 1:
                return c.cast(data, c.POINTER(c.c_ulong))[0]
            return None
        finally:
            self.x.XFree(data)

    def find(self, wanted, pid=None, exclude=None):
        """EN: Find a named top-level test window. RU: Найти тестовое окно по заголовку."""
        observed = set()
        for _ in range(150):
            root, parent, count = c.c_ulong(), c.c_ulong(), c.c_uint()
            children = c.POINTER(c.c_ulong)()
            main = self.x.XDefaultRootWindow(self.handle)
            if self.x.XQueryTree(self.handle, main, c.byref(root), c.byref(parent), c.byref(children), c.byref(count)):
                try:
                    for child in list(children[:count.value]):
                        if child == exclude or not self.visible(child, pid):
                            continue
                        name_utf8 = self.property(child, b"_NET_WM_NAME")
                        if isinstance(name_utf8, bytes) and wanted in name_utf8:
                            return child
                        name = c.c_char_p()
                        if self.x.XFetchName(self.handle, child, c.byref(name)) and name:
                            text = name.value
                            self.x.XFree(name)
                            if wanted in text:
                                return child
                            observed.add(text)
                        if pid and self.property(child, b"_NET_WM_PID") == pid and self.property(child, b"WM_CLASS"):
                            return child
                        if name_utf8:
                            observed.add(name_utf8)
                finally:
                    self.x.XFree(children)
            time.sleep(0.04)
        raise AssertionError("could not find native window " + repr((wanted, observed)))

    def visible(self, window, stage):
        """EN: Ignore unmapped and temporary SDL probe windows. RU: Пропустить скрытые и временные окна SDL."""
        class Attributes(c.Structure):
            """EN: Xlib XWindowAttributes layout. RU: Представление XWindowAttributes из Xlib."""
            _fields_ = [(name, c.c_int) for name in ("x", "y", "width", "height", "border", "depth")] + [
                ("visual", c.c_void_p), ("root", c.c_ulong), ("class_", c.c_int), ("bit_gravity", c.c_int),
                ("win_gravity", c.c_int), ("backing_store", c.c_int), ("backing_planes", c.c_ulong),
                ("backing_pixel", c.c_ulong), ("save_under", c.c_int), ("colormap", c.c_ulong),
                ("map_installed", c.c_int), ("map_state", c.c_int), ("events", c.c_long), ("your_events", c.c_long),
                ("do_not_propagate", c.c_long), ("override_redirect", c.c_int), ("screen", c.c_void_p)]

        attributes = Attributes()
        return (self.x.XGetWindowAttributes(self.handle, window, c.byref(attributes)) and
                attributes.map_state == 2 and (not stage or (attributes.width, attributes.height) == (32, 32)))

    def click(self, window, x=12, y=12):
        """EN: Give the test player a native left click. RU: Передать тестовому плееру нажатие левой кнопки."""
        self.x.XSetInputFocus(self.handle, window, 2, 0)
        self.x.XWarpPointer(self.handle, 0, window, 0, 0, 0, 0, x, y)
        self.xt.XTestFakeButtonEvent(self.handle, 1, 1, 0)
        self.xt.XTestFakeButtonEvent(self.handle, 1, 0, 0)
        self.x.XSync(self.handle, 0)

    def key(self, key, down):
        """EN: Queue one native key transition. RU: Поставить в очередь нажатие или отпускание клавиши."""
        code = self.x.XKeysymToKeycode(self.handle, self.x.XStringToKeysym(key.encode()))
        if not code:
            raise AssertionError("could not map " + key)
        self.xt.XTestFakeKeyEvent(self.handle, code, down, 0)

    def choose(self, window, path):
        """EN: Operate the GTK location entry, or dismiss the chooser with Escape.
        RU: Ввести путь через поле GTK или закрыть диалог клавишей Escape.
        """
        self.x.XSetInputFocus(self.handle, window, 2, 0)
        self.x.XSync(self.handle, 0)
        time.sleep(0.8)
        if path is not None:
            self.key("Control_L", 1)
            self.key("l", 1)
            self.key("l", 0)
            self.key("Control_L", 0)
            self.x.XSync(self.handle, 0)
            time.sleep(0.45)
            for char in str(path):
                key = {"/": "slash", ".": "period", "-": "minus", "_": "minus"}.get(char, char.lower())
                shifted = char == "_" or char.isupper()
                if shifted:
                    self.key("Shift_L", 1)
                self.key(key, 1)
                self.key(key, 0)
                if shifted:
                    self.key("Shift_L", 0)
                self.x.XSync(self.handle, 0)
                time.sleep(0.016)
            self.x.XSync(self.handle, 0)
            time.sleep(0.5)
        self.finish(path is None)

    def finish(self, cancel):
        """EN: Confirm or cancel the focused native dialog. RU: Подтвердить или отменить активный диалог."""
        key = "Escape" if cancel else "Return"
        self.key(key, 1)
        self.key(key, 0)
        self.x.XSync(self.handle, 0)

    def shortcut(self, window, modifier, key):
        """EN: Send a native accelerator to the named window. RU: Послать сочетание клавиш указанному окну."""
        self.x.XSetInputFocus(self.handle, window, 2, 0)
        self.x.XSync(self.handle, 0)
        time.sleep(0.45)
        self.key(modifier, 1)
        self.key(key, 1)
        self.key(key, 0)
        self.key(modifier, 0)
        self.x.XSync(self.handle, 0)

    def confirm(self, window):
        """EN: Confirm the default action in a visible GTK window. RU: Подтвердить действие по умолчанию в окне GTK."""
        self.x.XSetInputFocus(self.handle, window, 2, 0)
        self.x.XSync(self.handle, 0)
        time.sleep(0.85)
        self.finish(False)


def run(player, mode, display, path, multiple, cancel):
    """EN: Verify one actual chooser interaction and exact SWF result.
    RU: Проверить одно взаимодействие с диалогом и точный результат SWF.
    """
    received = threading.Event()
    media = movie(multiple, cancel)

    class Handler(BaseHTTPRequestHandler):
        """EN: Serve the local fixture and receive its script completion. RU: Выдать SWF и принять результат сценария."""

        def log_message(self, *_):
            """EN: Omit default protocol logs. RU: Отключить журнал протокола."""

        def do_GET(self):
            """EN: Serve the fixture SWF on loopback. RU: Выдать SWF по loopback."""
            self.send_response(200)
            self.send_header("Content-Length", str(len(media)))
            self.end_headers()
            self.wfile.write(media)

        def do_POST(self):
            """EN: Admit completion only with the expected authored marker. RU: Принять только заданную метку завершения."""
            data = self.rfile.read(int(self.headers["Content-Length"]))
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            if self.path == "/result" and data == b"result=passed":
                received.set()

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        threading.Thread(target=server.serve_forever, daemon=True).start()
        env = dict(os.environ, SDL_VIDEODRIVER="x11", SDL_RENDER_DRIVER="software", GTK_USE_PORTAL="0",
                   GSETTINGS_BACKEND="memory", FLASHVM_DIALOG_STATS="1",
                   NO_PROXY="127.0.0.1")
        profile = path.parent / (mode.strip("-") + str(int(multiple)) + str(int(cancel)))
        profile.mkdir()
        env.update(XDG_DATA_HOME=str(profile), XDG_CONFIG_HOME=str(profile))
        url = "http://127.0.0.1:%d/movie.swf" % server.server_port
        chooser_env(env)
        player = subprocess.Popen([player, mode, "--loads", "2", "--mute", url], env=env,
                                  stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        try:
            window = display.find(b"/movie.swf", player.pid)
            time.sleep(0.75)
            display.click(window)
            chooser = display.find(b"FlashVM: Select")
            check_no_gtk(player)
            display.choose(chooser, None if cancel else path)
            if not received.wait(1.5) and display.visible(chooser, False):
                # The native chooser may validate a typed filename before enabling its Open response.
                display.finish(cancel)
            if not received.wait(5):
                raise AssertionError(("script did not confirm the native selection", multiple, cancel))
        finally:
            player.terminate()
            out, errors = player.communicate(timeout=5)
            if errors:
                print(errors.decode(errors="replace"), file=sys.stderr, end="")
            if out:
                print(out.decode(errors="replace"), end="")
            server.shutdown()


def main():
    """EN: Require an explicitly isolated X11 display for input automation. RU: Требовать отдельный дисплей X11."""
    if not os.environ.get("FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"):
        raise SystemExit(77)
    os.environ["DISPLAY"] = os.environ["FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"]
    player, mode = sys.argv[1:]
    if mode == "--jit" and b"jit_backend=available" not in subprocess.check_output([player, "--version"]):
        raise SystemExit(77)
    display = Display()
    try:
        with tempfile.TemporaryDirectory(prefix="filechooser") as folder:
            path = Path(folder) / "sample.txt"
            path.write_bytes(b"ninebytes")
            for multiple, cancel in ((False, False), (True, False), (False, True), (True, True)):
                run(player, mode, display, path, multiple, cancel)
    finally:
        display.x.XCloseDisplay(display.handle)


if __name__ == "__main__":
    main()
