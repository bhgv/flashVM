#!/usr/bin/env python3
"""Write a controlled demonstration trace, never measurements of the current network."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts"))
from unibus_srecord import frame, integer


def report(values):
    """Wrap the demonstration feedback fields in one UniBus tag-zero record."""
    return frame(0, b"".join(integer(value) for value in values))


def main():
    """Keep file output in this replaceable CLI; the player accepts ordinary host reports."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="binary three-report output (overwritten)")
    args = parser.parse_args()
    # service, command, stream, epoch, window, expected, on-time, late, damaged, known, RTT-ms.
    windows = [
        (3, 1, 7, 1, 1, 6, 4, 0, 1, 1, 20),
        (3, 1, 7, 1, 2, 11, 11, 0, 0, 1, 20),
        (3, 1, 7, 1, 3, 6, 6, 0, 0, 1, 20),
    ]
    args.output.write_bytes(b"".join(report(window) for window in windows))
    print("feedback_windows=3 (controlled demonstration, not network measurements)")


if __name__ == "__main__":
    main()
