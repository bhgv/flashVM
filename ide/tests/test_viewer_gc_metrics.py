# Copyright (c) 2027 bhgv
"""EN: Exercise retained-heap regression criteria without an SDL renderer.
RU: Проверить критерии остаточной кучи без растеризатора SDL.
"""
import tempfile
import unittest
from pathlib import Path

from check_viewer_motion import check_gc, check_plateau


class ViewerGC(unittest.TestCase):
    def test_comparable_phases_and_formats(self):
        check_plateau([(1000, 100000), (2000, 300000), (9000, 900000), (8000, 800000),
                       (1020, 100032), (2010, 300100), (9010, 900050), (8010, 800050)], 2, True)

    def test_repeated_objects(self):
        with self.assertRaisesRegex(RuntimeError, "retained viewer GC growth"):
            check_plateau([(1000, 100000), (2000, 300000), (1300, 100000), (2000, 300000)], 2, False)

    def test_repeated_strings(self):
        with self.assertRaisesRegex(RuntimeError, "retained viewer GC growth"):
            check_plateau([(1000, 100000), (2000, 300000), (1000, 100000), (2000, 400000)], 2, False)

    def test_load_and_playback_records(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "metrics.log"
            row = ("full_gc 1 1000 1 100000\nfull_gc 0 1000 1 100000\nload_ms 50 0\n"
                   "full_gc 1 2000 1 300000\nfull_gc 0 2000 1 300000\nchanged_frames 6 2000\n")
            path.write_text(row * 3)
            check_gc(path, 0, 3, 0)
            path.write_text(row * 2 + row.replace("2000 1 300000", "2500 1 300000"))
            with self.assertRaisesRegex(RuntimeError, "retained viewer GC growth"):
                check_gc(path, 0, 3, 0)


if __name__ == "__main__":
    unittest.main()
