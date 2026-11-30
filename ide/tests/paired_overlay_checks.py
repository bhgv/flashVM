# Copyright (c) 2026 bhgv
"""Verify temporary vector decorations and touch cancellation. / Проверить временные контуры и отмену касания."""

import xml.etree.ElementTree as ET


# EN: Check the saved SVG and the captured pane with the selected cubic path.
# RU: Проверить сохранённый SVG и снимок панели с выделенной кубической кривой.
def verify_vector_overlays(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if len(shapes) != 1 or "C 120 30 220 30 292 80" not in shapes[0].attrib.get("d", ""):
        raise RuntimeError("touch cancellation or the node overlay changed the saved SVG")
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong overlay raster extent")

    # EN: Detect antialiased blue decorations within the SVG sheet.
    # RU: Найти сглаженные синие контуры внутри листа SVG.
    def blue(x, y):
        offset = len(header) + (960 * y + x) * 3
        red, green, blue = data[offset:offset + 3]
        return blue > green + 16 and green > red + 20

    # The cubic control points project to the white page above its red fill.
    if sum(blue(x, y) for y in range(419, 449) for x in range(130, 197)) < 10:
        raise RuntimeError("the node handles or cubic control guides are missing")
    print("PASS paired node and control overlays, contact cancellation and unchanged SVG")
    return data
