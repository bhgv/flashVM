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
    followup = sorted(map(int, (directory / "paired-drag-followup.txt").read_text().splitlines()))
    if len(followup) != 64 or min(followup) < 0:
        raise RuntimeError("missing successive drag press-to-present samples")
    cadence = [tuple(map(int, row.split())) for row in (directory / "paired-drag-cadence.txt").read_text().splitlines()]
    if len(cadence) != 6 or any(not 0 < us < 200_000 or frames < 2 for us, frames in cadence):
        raise RuntimeError(f"unresponsive fixed-cadence drag: {cadence}")
    first_moves = ", ".join(f"{us / 1000:.1f}" for us, _ in cadence)
    print(f"{mode}: first movement across six consecutive live drags {first_moves} ms")
    shelf, first_press, second_press = map(float, (directory / "paired-shelf-latency.txt").read_text().split())
    print(f"{mode}: visible shelf drop while DisVM stopped {shelf:.2f} ms")
    print(f"{mode}: first press {first_press:.2f} ms, repeat press {second_press:.2f} ms")
    print(f"{mode}: first move {samples[0] / 1000:.2f} ms, warmed median {median:.2f} ms, p95 {p95:.2f} ms")
    print(f"{mode}: successive captures median {followup[len(followup) // 2] / 1000:.2f} ms, "
          f"slowest {followup[-1] / 1000:.2f} ms")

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
    if pixel(200, 78) in title or pixel(236, 246) not in title or pixel(600, 78) in title or pixel(110, 356) in title:
        raise RuntimeError("the committed scene did not preserve the separate move and shelf drop")
    print("PASS shelf drop remained hidden through shutdown and final capture")
    return data
