# Copyright (c) 2026 bhgv
# EN: Verify native transport and live lease diagnostics on both production peer pairings.
# RU: Проверить диагностику транспорта и живых аренд в обеих штатных парах.
import argparse
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent  # Other test drivers in the same directory.


# EN: Run one existing functional fixture with diagnostics enabled and return its report.
# RU: Запустить существующий прикладной сценарий с диагностикой и вернуть его отчёт.
def report(script, values, options, expected=""):
    environment = dict(os.environ, STYXRPC_DIAGNOSTICS="1")
    command = [sys.executable, ROOT / script, *options]
    for name, value in values.items():
        command.extend(("--" + name, value))
    done = subprocess.run(command, env=environment, check=False, timeout=40,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if done.returncode or expected not in done.stdout:
        raise RuntimeError(done.stdout)
    print(done.stdout, end="")
    return done.stdout


# EN: Check that both native lanes did work and the registry released its leases.
# RU: Проверить работу обоих нативных направлений и освобождение аренд реестром.
def verify(result, peer):
    if not result["complete"]:
        raise RuntimeError(f"invalid diagnostic report: {result['errors']}")
    records = {(row["tag"], row["fields"]["engine"]): row for row in result["records"]}
    expected = {
        ("NATIVESTYXRPC_SERVER", peer),
        ("NATIVESTYXRPC_SERVER", "disvm"),
        ("NATIVESTYXRPC_NAMED", "disvm"),
    }
    if set(records) != expected or len(result["records"]) != len(expected):
        raise RuntimeError(f"unexpected diagnostic records: {result['records']}")
    for engine in (peer, "disvm"):
        row = records["NATIVESTYXRPC_SERVER", engine]
        wire = row["fields"]
        if not (int(wire["turns"]) >= int(wire["dispatch_samples"]) > 0 and
                int(wire["dispatch_max_ns"]) > 0 and wire["wait_samples"] == wire["turns"] and
                int(wire["owner_io_samples"]) > 0):
            raise RuntimeError(f"missing native dispatch in {row}")
    row = records["NATIVESTYXRPC_NAMED", "disvm"]
    named = {key: int(value) for key, value in row["fields"].items() if key != "engine"}
    if not (named["requests"] >= named["sends"] > 0 and named["receives"] > 0 and
            named["received_bytes"] > 0 and named["recv_wait_samples"] + named["send_wait_samples"] > 0):
        raise RuntimeError(f"missing named channel activity: {row}")
    if any(named[key] for key in ("names", "participants", "queued_frames", "waiting_senders",
                                  "waiting_receivers", "cells", "cell_holds", "carrier_tickets")):
        raise RuntimeError(f"registry did not drain after {peer}: {row}")


# EN: Check two peer pairings in the requested transport and DisVM execution mode.
# RU: Проверить обе пары на заданном транспорте и режиме DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    common_names = ("source", "runtime", "limbo")
    flash_names = ("player", "as2", "fir", "fir-opt", "swl")
    for name in (*common_names, *flash_names, "driver"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    for option in ("jit", "tcp"):
        parser.add_argument("--" + option, action="store_true")
    args = vars(parser.parse_args())
    common = {name: args[name] for name in common_names}
    flash = {name: args[name.replace("-", "_")] for name in flash_names}
    options = [f"--{option}" for option in ("jit", "tcp") if args[option]]
    sys.path.insert(0, str(args["source"] / "tools"))
    from runtime_stats import parse_styxrpc

    mixed_report = report("mixed_pair.py", {**common, **flash}, ["--named-buffer", *options])
    verify(parse_styxrpc(mixed_report, "FlashVM ↔ DisVM"), "flashvm")
    sdk_report = report("named_buffer_sdk.py", {**common, "driver": args["driver"]}, options)
    verify(parse_styxrpc(sdk_report, "C SDK ↔ DisVM"), "sdk")
    report("run.py", {**common, "flash-host": args["player"]}, ["--direction", "native-debug", *options],
           "PASS paired StyxRPC state profile")


if __name__ == "__main__":
    main()
