#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify SWF document names without requiring Java or external declarations.
Проверить имена документов SWF без Java и внешних объявлений.
"""
import struct
import unittest

from run_asc_trace import movie


def tags(data):
    """Read the produced SWF tag headers independently of the writer.
    Независимо от writer прочитать заголовки тегов полученного SWF.
    """
    assert data[:3] == b"FWS"
    assert struct.unpack_from("<I", data, 4)[0] == len(data)
    rectangle_bits = data[8] >> 3
    position = 8 + (5 + 4 * rectangle_bits + 7) // 8 + 4
    result = []
    while position < len(data):
        header, = struct.unpack_from("<H", data, position)
        position += 2
        code, size = header >> 6, header & 63
        if size == 63:
            size, = struct.unpack_from("<I", data, position)
            position += 4
        end = position + size
        assert end <= len(data)
        result.append((code, data[position:end]))
        position = end
    assert position == len(data)
    return result


class SymbolClassTests(unittest.TestCase):
    def test_explicit_and_plain_names(self):
        # EN: Check both short and long tag headers, preserve the dotted
        # class name, and ensure character id zero identifies the root.
        # RU: Проверить короткий/длинный тег и полное имя; id 0 — корень.
        for name in ("Demo", "demo.FiltersMovie", "pkg." + "LongName" * 10):
            with self.subTest(name=name):
                abc = b"\x10\x00"
                data = movie(abc, name, 9)
                self.assertEqual(data[3], 9)
                items = tags(data)
                self.assertEqual([code for code, _ in items], [69, 82, 76, 1, 0])
                self.assertEqual(items[1][1], b"\x01\x00\x00\x00\x00" + abc)
                self.assertEqual(items[2][1], b"\x01\x00\x00\x00" + name.encode("utf-8") + b"\x00")

    def test_eager_movie(self):
        # EN: Eager ABC must not carry a root class.
        # RU: ABC для немедленного исполнения не содержит класс корня.
        abc = b"\x10\x00"
        data = movie(abc, None, 10, 1024, 768)
        items = tags(data)
        self.assertEqual([code for code, _ in items], [69, 82, 1, 0])
        self.assertEqual(items[1][1], b"\x00" * 5 + abc)


if __name__ == "__main__":
    unittest.main()
