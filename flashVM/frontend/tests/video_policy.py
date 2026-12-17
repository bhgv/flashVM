#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify that the player's real HTTP policy transport grants pixel reads only for opted-in video.

Проверять допуск к пикселям через реальный HTTP-транспорт плеера при включённой проверке.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import threading

from http_cross_domain import Handler, ThreadingHTTPServer


class VideoHandler(Handler):
    """Serve the progressive fixture after the existing HTTP redirect and policy handlers.

    Передавать тестовое видео после штатных обработчиков перенаправления и политики.
    """

    def do_GET(self):
        """Resolve the same path on the source and final origin.

        Обработать одинаковый путь у источника и конечного узла.
        """
        path = self.path.partition("?")[0]
        if path == "/movie.swf":
            self.reply(200, self.server.movie)
        elif path == "/fixture.flv":
            self.server.calls.append(("GET", path))
            if self.server.destination:
                self.reply(302, b"", (("Location", self.server.destination),))
            else:
                self.reply(200, self.server.video)
        else:
            super().do_GET()


def check(player, mode, source, target):
    """Run the same redirected request with both policy settings and check displayed pixels.

    Выполнить один и тот же запрос с перенаправлением при двух настройках и сверить пиксели.
    """
    for policy, picture in (("no", "picture denied 2123 112233"), ("yes", "picture ec0000")):
        target.calls.clear()
        source.calls.clear()
        url = f"http://127.0.0.1:{source.server_port}/movie.swf?policy={policy}"
        result = subprocess.run(
            [player, mode, url],
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                     NO_PROXY="localhost,127.0.0.1"),
            capture_output=True,
            text=True,
            timeout=15,
        )
        if result.returncode == 77:
            return 77
        expected = [("GET", "/crossdomain.xml"), ("GET", "/fixture.flv")]
        if result.returncode or target.calls != expected or picture not in result.stdout.splitlines():
            raise AssertionError((policy, source.calls, target.calls, result.stdout, result.stderr))
    return 0


def main():
    """Serve the SWF and its two origins on loopback and release both servers on exit.

    Обслуживать SWF с двух адресов loopback и закрыть оба сервера при выходе.
    """
    player, mode, swf_path, video_path = sys.argv[1:]
    swf = Path(swf_path).read_bytes()
    video = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", Path(video_path).read_text()))
    with (
        ThreadingHTTPServer(("127.0.0.1", 0), VideoHandler) as source,
        ThreadingHTTPServer(("127.0.0.1", 0), VideoHandler) as target,
    ):
        source.movie = swf
        source.calls = []
        source.destination = f"http://localhost:{target.server_port}/fixture.flv"
        target.calls = []
        target.destination = None
        target.policy = (200, b'<cross-domain-policy><allow-access-from domain="127.0.0.1"/>'
                         b'</cross-domain-policy>', ())
        target.video = video
        threads = [threading.Thread(target=server.serve_forever, daemon=True) for server in (source, target)]
        for thread in threads:
            thread.start()
        try:
            return check(player, mode, source, target)
        finally:
            source.shutdown()
            target.shutdown()
            for thread in threads:
                thread.join()


if __name__ == "__main__":
    raise SystemExit(main())
