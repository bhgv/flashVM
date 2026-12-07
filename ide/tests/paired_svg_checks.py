# Copyright (c) 2026 bhgv
# EN: Verify SVG documents and captured pixels from the paired SDL player.
# RU: Проверить SVG и захваченные пиксели парного плеера SDL.

import xml.etree.ElementTree as ET

RECT_AT_FIT = "M 338 290 L 803 290 L 803 531 L 338 531 Z"  # Camera reset fixture / сценарий сброса камеры.


# EN: Require the renamed contour and the original named primitive in the saved file.
# RU: Проверить переименованный контур и исходную именованную фигуру в файле.
def verify_object_id(drawing):
    shapes = list(ET.parse(drawing).getroot())
    if ([shape.attrib.get("id") for shape in shapes] != ["hero.sprite", "reserved"]
            or "M 60 80 " in shapes[0].attrib["d"] or shapes[0].attrib["fill"] != "#e04444"
            or not shapes[1].attrib["d"].startswith("M 540 130 ")):
        raise RuntimeError("the named move and untouched primitive must survive Save: " +
                           drawing.read_text(encoding="utf-8"))


# EN: Verify the exact X move, the added shape and their rendered pixels.
# RU: Проверить точный перенос по X, добавленную фигуру и их растр.
def verify_vector(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    rectangle = "M 270 260 L 783 260 L 783 526 L 270 526 Z"
    if (len(shapes) != 2 or not shapes[0].attrib.get("d", "").startswith("M 136 80 C 196 30 296 30 368 80 ")
            or shapes[1].attrib.get("d", "").strip() != rectangle):
        raise RuntimeError("the saved SVG must contain the shifted cubic and new closed shape: " +
                           drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong vector desktop raster extent")
    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    original = sum(pixel(x, y) == bytes.fromhex("e04444") for x in range(195, 257) for y in range(468, 538))
    # EN/RU: The fitted bottom edge covers two rows / Нижняя граница вписанной фигуры занимает две строки.
    added = sum(pixel(x, 592) == bytes.fromhex("d4dff3") and pixel(x, 593) == bytes.fromhex("f0f3fb")
                for x in range(235, 360))
    if original < 1000 or added < 80:
        raise RuntimeError("the raster lost the SVG fill or the added rectangle")
    print("PASS SVG opened, rendered across fragments, edited with SDL2 and saved through Dis")
    return data


# EN: Check exact SVG points before/after reset and the clipped final camera.
# RU: Проверить точные координаты SVG до и после сброса и обрезку итоговой камеры.
def verify_vector_camera(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    # EN/RU: Wheel and marquee set 217% around (515, 334) / Колесо и рамка дают 217% с центром (515, 334).
    if (len(shapes) != 3 or "C 120 30 220 30 292 80" not in shapes[0].attrib["d"]
            or shapes[1].attrib["d"].strip() != "M 440 329 L 655 329 L 655 440 L 440 440 Z"
            or shapes[2].attrib["d"].strip() != RECT_AT_FIT):
        raise RuntimeError("the camera did not remap the drawing gesture: " + drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong camera desktop raster extent")
    # The zoomed curve crosses the top of the white viewport; the pane gutter
    # one pixel above it must retain its background.
    expected = ((180, 411, "e04444"), (180, 410, "f2f3f1"), (230, 480, "e04444"), (260, 480, "ffffff"))
    for x, y, rgb in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != rgb:
            raise RuntimeError(f"wrong camera projection or clip at {x},{y}")
    print("PASS SVG camera wheel, marquee, reset, saved page coordinates and clipped raster")
    return data


# EN: Match the surviving brush contour and its separate final area in the raster.
# RU: Проверить единственный сохранённый штрих и его отдельную область на растре.
def verify_local_ink(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if (len(shapes) != 2 or shapes[0].attrib["fill"] != "#e04444"
            or shapes[1].attrib["fill"] != "#245ac4" or "Z" not in shapes[1].attrib["d"]):
        raise RuntimeError("expected one committed brush contour: " + drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong local ink raster extent")

    def pixel(x, y):
        at = len(header) + (960 * y + x) * 3
        return data[at:at + 3].hex()

    if pixel(255, 490) != "ffffff" or pixel(255, 518) != "245ac4" or pixel(376, 523) != "245ac4":
        raise RuntimeError("canceled preview leaked or released contour lost its later samples")
    print("PASS local ink preview, cancellation and one saved multi-fragment stroke")
    return data


# EN: Read the persisted colour islands and the real gap exposed by moving the stroke.
# RU: Проверить сохранённые островки и просвет после переноса мазка по реальным пикселям.
def verify_merge_drawing(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.attrib.get("fill") for shape in shapes] != ["#e04444", "#e04444", "#245ac4"]:
        raise RuntimeError("expected two red islands and the moved blue stroke\n" +
                           drawing.read_text(encoding="utf-8"))
    if shapes[2].attrib.get("d", "").count("C") != 4:
        raise RuntimeError("moved straight stroke lost its four cubic arcs")
    upper = shapes[0].attrib.get("d", "")
    if upper.count("C 120 30 220 30 292 80") != 1 or upper.count("M 260 94 L 260 121 L 280 121 L 280 94") != 1:
        raise RuntimeError("vector cut lost the original cubic or hole of the doubled source\n" +
                           drawing.read_text(encoding="utf-8"))
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong Merge Drawing raster extent")
    expected = ((215, 143, "e04444"), (215, 159, "ffffff"), (215, 174, "e04444"),
                (195, 258, "245ac4"), (212, 129, "ffffff"), (206, 129, "e04444"))
    for x, y, color in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != color:
            raise RuntimeError(f"wrong Merge Drawing pixel at {x},{y}: {data[at:at + 3].hex()}")
    print("PASS paired Merge Drawing preserves the cubic and hole of the doubled source")
    return data


# EN: Match the closed and long open pointer gestures against saved SVG and pixels.
# RU: Сверить замкнутый и длинный открытый жесты по сохранённому SVG и пикселям.
def verify_brush_sweep(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.attrib.get("fill") for shape in shapes] != ["#245ac4", "#245ac4"]:
        raise RuntimeError("expected independent closed and open blue sweeps")
    outline = shapes[0].attrib.get("d", "")
    if outline.count("M") != 2 or outline.count("C") != 4:
        raise RuntimeError(f"closed sweep lost its hole or fixed-nib corners: {outline}")
    open_sweep = shapes[1].attrib.get("d", "")
    if len(open_sweep) <= 957 or open_sweep.count("M") != 1 or open_sweep.count("C") < 43:
        raise RuntimeError(f"open sweep lost its multi-fragment cubic contour: {open_sweep}")
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong brush sweep raster extent")
    expected = ((220, 448, "245ac4"), (220, 540, "245ac4"), (160, 490, "245ac4"),
                (285, 490, "245ac4"), (220, 490, "ffffff"), (146, 490, "ffffff"),
                (204, 477, "ffffff"), (210, 470, "ffffff"),
                (170, 556, "245ac4"), (395, 560, "245ac4"), (260, 568, "ffffff"))
    for x, y, color in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != color:
            raise RuntimeError(f"wrong brush sweep pixel at {x},{y}: {data[at:at + 3].hex()}")
    print("PASS 40 ms brush anchors, editable loop, and multi-fragment cubic open sweep")
    return data


# EN: Check both editable controls and the raster coverage of three round sweeps.
# RU: Проверить редактируемые ручки и пиксели заливки трёх мазков круглой кисти.
def verify_brush_curves(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.get("fill") for shape in shapes] != ["#245ac4"] * 3:
        raise RuntimeError("expected three independent brush fills")
    arc, crossing, loop = [shape.get("d", "") for shape in shapes]
    if arc.count("M") != 1 or arc.count("Z") != 1 or "L" in arc or not 6 <= arc.count("C") <= 10:
        raise RuntimeError(f"open arc missing its two curved walls and round ends: {arc}")
    if crossing.count("M") != 2 or crossing.count("Z") != 2:
        raise RuntimeError(f"crossing did not get one exterior and one hole: {crossing}")
    rings = loop.split("M ")[1:]
    if len(rings) != 2 or any(ring.count("C") < 3 or ring.count("Z") != 1 for ring in rings):
        raise RuntimeError(f"circular loop lost its editable curved walls: {loop}")
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong brush curve raster extent")
    expected = ((222, 127, "245ac4"), (200, 144, "ffffff"),
                (334, 165, "245ac4"), (334, 204, "ffffff"),
                (197, 185, "245ac4"), (197, 215, "ffffff"))
    for x, y, color in expected:
        at = len(header) + (960 * y + x) * 3
        if data[at:at + 3].hex() != color:
            raise RuntimeError(f"wrong brush curve pixel at {x},{y}: {data[at:at + 3].hex()}")
    print("PASS cubic brush walls, united crossing and circular hole")
    return data


# EN: Verify the immediately saved SVG and raster from one ten-crossing stroke.
# RU: Проверить SVG и растр мазка с десятью пересечениями при сохранении сразу после отпускания.
def verify_long_brush(drawing, capture):
    shapes = list(ET.parse(drawing).getroot())
    if [shape.get("fill") for shape in shapes] != ["#245ac4"]:
        raise RuntimeError("expected one saved brush fill")
    outline = shapes[0].get("d", "")
    if outline.count("M") != 11 or outline.count("Z") != 11 or outline.count("C") < 20:
        raise RuntimeError(f"expected a cubic brush contour with ten holes, got {outline.count('M')} rings")
    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong long brush raster extent")
    for row in range(2):
        y = 114 + 60 * row
        for column in range(5):
            x = 170 + 45 * column
            filled_x = x + (19 if not row else 13)
            hole = len(header) + 3 * (960 * (y + 32) + x + 16)
            if data[hole:hole + 3] != b"\xff\xff\xff":
                raise RuntimeError(f"long brush hole is filled at {x + 16},{y + 32}")
            edge = len(header) + 3 * (960 * (y + 43) + filled_x)
            red, green, blue = data[edge:edge + 3]
            if red > 0x7f or blue < 0xc4 or not red < green < blue:
                raise RuntimeError(f"missing long brush at {filled_x},{y + 43}")
    print("PASS one editable brush fill with ten holes saved before acknowledged shutdown")
    return data
