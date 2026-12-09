# Copyright (c) 2026 bhgv
"""Verify the IDE clipboard from another desktop process. / Проверить буфер IDE из другого процесса."""

import argparse
import ctypes
from ctypes.util import find_library
from pathlib import Path
import time

TAIL = b"Clipboard tail probe\n"  # Final marker from the long crash-report fixture.
VIDEO = 0x20  # SDL_INIT_VIDEO.


# EN: Read the real compositor clipboard while the IDE still owns its selection.
# RU: Прочитать буфер рабочего стола, пока IDE ещё владеет содержимым.
def read_peer(expected, timeout):
    library = find_library("SDL2-2.0") or "libSDL2-2.0.so.0"
    sdl = ctypes.CDLL(library)
    sdl.SDL_GetClipboardText.restype = ctypes.c_void_p
    sdl.SDL_GetCurrentVideoDriver.restype = ctypes.c_char_p
    sdl.SDL_GetError.restype = ctypes.c_char_p
    sdl.SDL_free.argtypes = (ctypes.c_void_p,)
    if sdl.SDL_Init(VIDEO):
        raise RuntimeError(sdl.SDL_GetError().decode(errors="replace"))
    try:
        driver = sdl.SDL_GetCurrentVideoDriver()
        if driver not in (b"x11", b"wayland"):
            raise RuntimeError(f"expected a desktop clipboard backend, got {driver!r}")
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            if expected.is_file():
                wanted = expected.read_bytes()
                if TAIL in wanted:
                    data = sdl.SDL_GetClipboardText()
                    if data:
                        try:
                            actual = ctypes.string_at(data)
                            if actual == wanted:
                                return driver.decode(), len(actual)
                        finally:
                            sdl.SDL_free(data)
            time.sleep(0.025)
    finally:
        sdl.SDL_Quit()
    raise RuntimeError("another process did not receive the exact report before the IDE exited")


# EN: Wait for the probe's expected file on the same display and compare every byte.
# RU: Дождаться файла ожиданий теста в том же сеансе и сравнить каждый байт.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--expected", type=Path, required=True)
    parser.add_argument("--timeout", type=float, default=90)
    args = parser.parse_args()
    driver, count = read_peer(args.expected, args.timeout)
    print(f"PASS {driver}: independent application read all {count} report bytes", flush=True)


if __name__ == "__main__":
    main()
