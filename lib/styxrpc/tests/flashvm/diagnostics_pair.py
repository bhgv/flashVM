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
def report(script, values, options, expected="", instructions=False):
    environment = dict(os.environ, STYXRPC_DIAGNOSTICS="1")
    if instructions:
        environment["VM_INSTRUCTION_PROFILE"] = "1"
        environment["VM_FUNCTION_PROFILE"] = "1"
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


# EN: Verify nested round trips and actual opcode activity on both machines.
# RU: Проверить вложенные вызовы и реальные операции инструкций обеих машин.
def verify_profile(profile, engine, jit):
    if not profile["complete"]:
        raise RuntimeError(f"invalid call or opcode profile: {profile['errors']}")
    rows = profile["records"]
    calls = [row["fields"] for row in rows if row["tag"] == "NATIVESTYXRPC_CALL"
             and row["fields"]["engine"] == engine]
    targets = {"disvm": "retained", "flashvm": "ask"}
    if not any(row["outcome"] == "ok" and int(row["elapsed_ns"]) > 0 and
               row["function"] == targets[engine] and row["module"] != "-" for row in calls):
        raise RuntimeError(f"missing completed round trip from {engine}: {calls}")
    if len({row["id"] for row in calls}) != len(calls):
        raise RuntimeError(f"duplicate measured call from {engine}")
    ran = {row["fields"]["engine"] for row in rows if row["tag"] == "NATIVEVM_OPCODE"
           and row["fields"]["vm"] == engine}
    if ("jit" if jit else "interpreter") not in ran or (not jit and "jit" in ran):
        raise RuntimeError(f"unexpected execution paths for {engine}: {ran}")
    functions = [row["fields"] for row in rows if row["tag"] == "NATIVEVM_FUNCTION"]
    if engine == "flashvm":
        expected = {"flashvm": "reenterFile", "disvm": "ask"}
        for vm, function in expected.items():
            if not any(row["engine"] == vm and row["function"] == function and int(row["total_ns"]) > 0
                       for row in functions):
                raise RuntimeError(f"missing guest function {vm}:{function}: {functions}")
    elif not any(row["engine"] == "disvm" and int(row["calls"]) > 0 for row in functions):
        raise RuntimeError("missing Dis guest timing summary")


# EN: Require matching frame fingerprints on both sides of a real reissued reference.
# RU: Сверить отпечатки кадров с обеих сторон реальной перевыдачи ссылки.
def verify_live_trace(result, reference_traces):
    if not result["complete"]:
        raise RuntimeError(f"invalid live trace: {result['errors']}")
    traces = reference_traces(result["records"])

    def exchange(events, sender, receiver):
        return ({row["frame"] for row in events if row["engine"] == sender and row["event"] == "send"} &
                {row["frame"] for row in events if row["engine"] == receiver and row["event"] == "recv"})

    for events in traces.values():
        for event in events:
            if event["event"] != "relay" or event["engine"] != "flashvm":
                continue
            upstream = traces.get(event["related"], ())
            if (exchange(upstream, "disvm", "flashvm") and exchange(events, "flashvm", "disvm") and
                    any(row["event"] == "field_write" and row["engine"] == "disvm" and
                        row["result"] == "1" for row in events) and
                    any(row["event"] == "owner_write" and row["engine"] == "disvm" and
                        row["result"] == "1" for row in upstream)):
                return
    raise RuntimeError("missing trace from original send through Flash relay to native field write")


# EN: Check two peer pairings in the requested transport and DisVM execution mode.
# RU: Проверить обе пары на заданном транспорте и режиме DisVM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    common_names = ("source", "runtime", "limbo")
    flash_names = ("player", "as2", "fir", "fir-opt", "swl")
    for name in (*common_names, *flash_names, "driver", "reenter-driver"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    for option in ("jit", "tcp"):
        parser.add_argument("--" + option, action="store_true")
    args = vars(parser.parse_args())
    common = {name: args[name] for name in common_names}
    flash = {name: args[name.replace("-", "_")] for name in flash_names}
    options = [f"--{option}" for option in ("jit", "tcp") if args[option]]
    sys.path.insert(0, str(args["source"] / "tools"))
    from runtime_stats import parse_styxrpc, reference_traces

    mixed_report = report("mixed_pair.py", {**common, **flash}, ["--named-buffer", *options])
    verify(parse_styxrpc(mixed_report, "FlashVM ↔ DisVM"), "flashvm")
    sdk_report = report("named_buffer_sdk.py", {**common, "driver": args["driver"]}, options)
    verify(parse_styxrpc(sdk_report, "C SDK ↔ DisVM"), "sdk")
    for fixture, caller in (("reenter", "flashvm"), ("result-channels", "disvm")):
        measured = report("mixed_pair.py", {**common, **flash}, [f"--{fixture}", *options], instructions=True)
        verify_profile(parse_styxrpc(measured, fixture), caller, args["jit"])
    live = report("mixed_pair.py", {**common, **flash}, ["--live-stage", *options])
    verify_live_trace(parse_styxrpc(live, "live-stage"), reference_traces)
    measured = report("live_stage_sdk.py", {**common, "driver": args["reenter_driver"]},
                      ["--reenter", *options])
    calls = parse_styxrpc(measured, "C SDK calls")
    outcomes = {row["fields"]["outcome"] for row in calls["records"] if row["tag"] == "NATIVESTYXRPC_CALL"
                and row["fields"]["engine"] == "sdk" and row["fields"]["module"] != "-"
                and row["fields"]["function"] == "ask" and int(row["fields"]["elapsed_ns"]) > 0}
    if not calls["complete"] or not {"ok", "remote_error", "cancelled_uncertain"} <= outcomes:
        raise RuntimeError(f"incomplete C SDK call outcomes: {outcomes}")
    report("run.py", {**common, "flash-host": args["player"]}, ["--direction", "native-debug", *options],
           "PASS paired StyxRPC state profile")


if __name__ == "__main__":
    main()
