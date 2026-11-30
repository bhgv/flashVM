# Copyright (c) 2026 bhgv
"""Check the drop and real SDL latency. / Проверить итог переноса и задержку SDL."""


# EN: Verify the final committed scene and report cold and warmed latency separately.
# RU: Проверить итоговую сцену и отдельно вывести задержку первого и последующих кадров.
def verify_local_drag(directory, capture, mode):
    samples = list(map(int, (directory / "paired-drag-latency.txt").read_text().splitlines()))
    if len(samples) != 48 or min(samples) < 0:
        raise RuntimeError("missing drag motion-to-present samples")
    warmed = sorted(samples[1:])
    median = warmed[len(warmed) // 2] / 1000
    p95 = warmed[(len(warmed) * 95 + 99) // 100 - 1] / 1000
    print(f"{mode}: first move {samples[0] / 1000:.2f} ms, warmed median {median:.2f} ms, p95 {p95:.2f} ms")

    header = b"P6\n960 640\n255\n"
    data = capture.read_bytes()
    if not data.startswith(header) or len(data) != len(header) + 960 * 640 * 3:
        raise RuntimeError("wrong dropped desktop extent")

    # EN: Return one RGB pixel from the complete 960-by-640 frame.
    # RU: Прочитать пиксель RGB итогового кадра 960 на 640.
    def pixel(x, y):
        at = len(header) + 3 * (960 * y + x)
        return data[at:at + 3].hex()

    title = ("9bc1d3", "6ba3be")
    if pixel(200, 78) in title or pixel(236, 246) not in title:
        raise RuntimeError(f"drop was not applied by Dis: original={pixel(200, 78)}, drop={pixel(236, 246)}")
    print("PASS one committed drop after a native-only window drag")
    return data
