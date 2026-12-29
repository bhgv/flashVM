# Copyright (c) 2026 bhgv
"""Check rendered desktop text, selection and MDI. / Проверить растр, выделение и MDI."""


# EN: Check the composed 960 × 640 desktop rather than just the protocol output.
# RU: Проверить собранный растр desktop 960 × 640 вместе с обменом по протоколу.
def verify_pixels(path, text, window=False):
    header = b"P6\n960 640\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong desktop raster extent")
    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    # EN: Sample both shelves, active border, title bars and all four pane bodies.
    # RU: Проверить обе полки, активную рамку, заголовки и фон всех четырёх панелей.
    expected = ((5, 400, "484e50"), (858, 400, "676e70"), (954, 400, "494f51"),
                (90, 52, "535a5c"), (100, 254, "2885d9"), (300, 20, "6ba3be"),
                (300, 284, "6ba3be"), (200, 110, "f2f3f1"), (200, 400, "f2f3f1"),
                (500, 100, "f2f3f1"), (800, 400, "f2f3f1"))
    for x, y, color in expected:
        actual = pixel(x, y).hex()
        if actual != color:
            raise RuntimeError(f"desktop raster at {x},{y}: expected {color}, received {actual}")
    print("PASS desktop raster: restored stage, translucent rails and original window chrome")
    if text:
        start = 138 if window else 102  # EN/RU: Windowed line-number gutter / Поле номеров строк в окне.
        caption = sum(pixel(x, y)[0] > 170 for y in range(15, 27) for x in range(102, 217))
        first_letter = sum(pixel(x, y)[0] < 150 for y in range(37, 52) for x in range(start, start + 7))
        edit = sum(pixel(x, y)[0] < 150 for y in range(37, 52) for x in range(start + 7, start + 46))
        console = sum(pixel(x, y)[0] < 150 for y in range(300, 318) for x in range(102, 222))
        if caption < 40 or first_letter < 8 or edit < 40 or console < 40:
            raise RuntimeError(f"missing desktop text pixels: {caption=}, {first_letter=}, {edit=}, {console=}")
        print("PASS TextField ink: editor caption, Unicode edit and console")
    return data


# EN: Verify painted content in the active and hidden/reordered cards and a transparent map cursor.
# RU: Проверить содержимое активной и переставленной скрытой карточки и прозрачную рамку карты.
def verify_thumbnails(path):
    header = b"P6\n960 640\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong thumbnail desktop raster extent")

    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    expected = ((10, 73, "ecf3f9"), (10, 345, "f2f3f3"), (40, 410, "f2f3f1"),
                (924, 432, "f2f3f1"), (924, 560, "444c58"))
    for x, y, color in expected:
        if pixel(x, y).hex() != color:
            raise RuntimeError(f"live thumbnail or map pixels at {x},{y}: {pixel(x, y).hex()} != {color}")
    # The miniature font occupies fractions of pixels against the pale card.
    for top in (132, 404):
        ink = sum(pixel(x, y)[0] < 230 for y in range(top, top + 4) for x in range(9, 31))
        if ink < 6:
            raise RuntimeError(f"preview contained no document ink at row {top}: {ink=}")
    outline = 0
    for y in range(410, 450):
        for x in range(908, 952):
            red, green, blue = pixel(x, y)
            outline += red - blue > 60 and green - blue > 40
    if outline < 80:
        raise RuntimeError("the overview viewport outline is missing from the raster")
    print("PASS live shelf/map rasters, MDI reveal through cards, and reordered inactive preview")
    return data


# EN: Check the actual placement, length and caret edge of the final native selection.
# RU: Проверить положение, длину и границу каретки в итоговом выделении мышью.
def verify_selection(path):
    header = b"P6\n960 640\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong native desktop raster extent")

    def pixel(x, y):
        offset = len(header) + (960 * y + x) * 3
        return data[offset:offset + 3]

    selected = bytes.fromhex("ccdeff")
    if pixel(180, 72) != bytes.fromhex("535a5c") or pixel(200, 84) != bytes.fromhex("6ba3be"):
        raise RuntimeError("Ctrl+wheel did not move the header to the scaled desktop position")
    highlight = sum(pixel(x, y) == selected for y in range(106, 125) for x in range(144, 158))
    suffix = sum(pixel(x, y) == selected for y in range(106, 125) for x in range(160, 192))
    caret = sum(pixel(158, y) == bytes.fromhex("2355aa") for y in range(106, 125))
    if highlight < 80 or suffix or caret < 12:
        raise RuntimeError(f"selection and caret differ: {highlight=}, {suffix=}, {caret=}")
    print("PASS SDL2 pointer selection and Ctrl+wheel: two Unicode scalars with a visible scaled caret")
    return data


# EN: Check the native resize extent and the visible active MDI tab and body.
# RU: Проверить новый размер окна, активную вкладку MDI и её содержимое.
def verify_mdi(path):
    width, height = 860, 620
    header = b"P6\n860 620\n255\n"
    data = path.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + width * height * 3:
        raise RuntimeError("SDL resize did not publish the matching 860 × 620 scene")

    def pixel(x, y):
        offset = len(header) + (width * y + x) * 3
        return data[offset:offset + 3]

    expected = ((180, 86, "6ba3be"), (230, 112, "b7d9e7"), (590, 112, "53616b"), (230, 145, "6ba3be"))
    for x, y, color in expected:
        if pixel(x, y).hex() != color:
            raise RuntimeError(f"resized MDI raster at {x},{y}: {pixel(x, y).hex()} != {color}")
    ink = sum(pixel(x, y)[0] < 150 for y in range(160, 178) for x in range(110, 168))
    if ink < 40:
        raise RuntimeError(f"the selected MDI child's body was not drawn: {ink=}")
    print("PASS SDL2 window resize and MDI: acknowledged extent, active tab and nested editor raster")
    return data
