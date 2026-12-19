# Copyright (c) 2026 bhgv
"""Validate the timing summary without starting a desktop pair.
Проверить сводку замеров без запуска парного стола.
"""
import unittest

from check_installed_svg_startup import measurement


# EN: Include unrelated startup and shutdown frames outside the measured input interval.
# RU: Добавить кадры запуска и завершения вне интервала измерения ввода.
def fixture():
    rows = ["SVG_FIRST 100", "FVM_PAIRED_FRAME 50 999", "SVG_PEAK_KIB 128 64"]
    for index in range(32):
        rows.append(f"FVM_PAIRED_FRAME {101 + index * 100} {index + 1}")
        rows.append(f"SVG_RESPONSE {150 + index * 100} 40 {100 if index % 2 else 120}")
    rows.append("FVM_PAIRED_FRAME 4000 999")
    return "\n".join(rows)


# EN: Guard comparable samples and the nearest-rank p95 used in the installed matrix.
# RU: Проверить сопоставимость выборок и p95 по ближайшему рангу в матрице установок.
class InstalledTiming(unittest.TestCase):


    # EN: The 31st of 32 frames supplies p95. Exclude both out-of-window samples.
    # RU: Взять 31-й из 32 кадров для p95. Исключить оба кадра вне окна.
    def test_summary(self):
        actual = measurement(fixture(), 25)
        self.assertEqual(actual, "startup_ms=75.0 input_median_ms=40.0 input_p95_ms=40.0 "
                         "frame_p95_ms=31.00 frames=32 flashvm_peak_KiB=128 disvm_peak_KiB=64")


    # EN: Reject partial sequences, invalid durations, repeated areas and missing RSS.
    # RU: Отказаться от неполной серии, неверной длительности, повтора площади и отсутствующего RSS.
    def test_bad_samples(self):
        for old, new in (("128 64", "0 64"), ("SVG_RESPONSE", "missing"), ("101 1", "101 nan"),
                         ("101 1", "9 1"), ("150 40 120", "150 40 100"), ("150 40", "150 -1")):
            with self.subTest(sample=old, replacement=new):
                with self.assertRaises(RuntimeError):
                    measurement(fixture().replace(old, new, 1), 25)


if __name__ == "__main__":
    unittest.main()
