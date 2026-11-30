# Copyright (c) 2026 bhgv
# EN: Independent tag/integer/CRC oracle for the complete named negotiation and renewal format.
# RU: Независимый эталон тега, числа и CRC полного формата именованного согласования и сброса.
import random
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[6] / "flashVM/scripts"))
from unibus_srecord import frame, integer


# EN/RU: Send deterministic legal fields to one native process, compare every output byte and record count.
# Передать допустимые поля одному native-процессу и сравнить каждый байт и число записей.
def main():
    rng = random.Random(20261119)
    lines = []
    expected = []
    for command in range(1, 7):
        for index in range(202):
            operation = (1 << 64) - 1 if index == 0 else rng.getrandbits(64) or 1
            lane = (1 << 32) - 1 if index == 0 else rng.getrandbits(32) or 1
            limit = rng.randint(1, 16777216) if command <= 3 else 0
            window = (rng.getrandbits(63) or 1) if command <= 3 else 0
            tag = rng.getrandbits(32) if command >= 4 else 0
            boundary = ((1 << 64) - 1 if index == 0 else rng.getrandbits(64)) if command >= 4 else 0
            fields = [operation, lane, limit, window, tag, boundary]
            body = frame(0, b"unibus.order.v1") + frame(command, b"".join(integer(v) for v in fields))
            expected.append(body.hex())
            lines.append(f"{command} {operation >> 32:x} {operation & 0xffffffff:x} {lane:x} {limit} "
                         f"{window >> 32:x} {window & 0xffffffff:x} {tag:x} {boundary >> 32:x} {boundary & 0xffffffff:x}\n")
    actual = subprocess.run([sys.argv[1]], input="".join(lines), capture_output=True, text=True, check=True)
    if actual.stdout.splitlines() != expected:
        raise RuntimeError("named service differs from independent tag/integer/CRC oracle")
    print(f"PASS {len(expected)} independent named-service wire vectors")


if __name__ == "__main__":
    main()
