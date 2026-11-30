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
    records = {}
    for line in done.stdout.splitlines():
        if line.startswith("NATIVESTYXRPC_"):
            fields = dict(word.split("=", 1) for word in line.split()[1:])
            engine = fields.pop("engine")
            if engine in records:
                raise RuntimeError(f"duplicate diagnostics for {engine}")
            records[engine] = {key: int(value) for key, value in fields.items()}
    return records


# EN: Check that a true workload performed and timed native dispatch and drained its leases.
# RU: Проверить измеренную нативную диспетчеризацию и освобождение аренд после реальной нагрузки.
def verify(records, peer):
    wire = records[peer]
    named = records["disvm"]
    if not (wire["turns"] >= wire["dispatch_samples"] > 0 and
            wire["dispatch_ns"] >= wire["dispatch_max_ns"] > 0 and wire["wait_samples"] == wire["turns"] and
            named["requests"] >= named["sends"] > 0 and named["receives"] > 0 and named["received_bytes"] > 0 and
            named["recv_wait_ns"] >= named["recv_wait_max_ns"] and
            named["send_wait_ns"] >= named["send_wait_max_ns"] and
            named["recv_wait_samples"] + named["send_wait_samples"] > 0):
        raise RuntimeError(f"missing activity in {records}")
    if any(named[key] for key in ("names", "participants", "queued_frames", "waiting_senders",
                                  "waiting_receivers", "cells", "cell_holds", "carrier_tickets")):
        raise RuntimeError(f"registry did not drain after {peer}: {named}")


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
    verify(report("mixed_pair.py", {**common, **flash}, ["--named-buffer", *options]), "flashvm")
    verify(report("named_buffer_sdk.py", {**common, "driver": args["driver"]}, options), "sdk")
    report("run.py", {**common, "flash-host": args["player"]}, ["--direction", "native-debug", *options],
           "PASS paired StyxRPC state profile")


if __name__ == "__main__":
    main()
