#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Normalize existing native diagnostic reports without losing counters or integer precision.
# RU: Нормализовать native diagnostic reports без потери counters и integer precision.
import argparse
import json
from pathlib import Path
import re
import sys

TAG = re.compile(r"(?:NATIVE|PROXY|MANAGED)[A-Z0-9_]*\Z")  # Extensible diagnostic families.
ENCODED_NAME = re.compile(r"(?:-|(?:[A-Za-z0-9._/]|%[A-F0-9]{2})+)\Z")  # One escaped diagnostic field.
KEY = re.compile(r"[A-Za-z_][A-Za-z0-9_]*\Z")  # Stable field names, not expressions.
REF_ID = re.compile(r"[0-9a-f]{16}\Z")  # Fingerprinted capability or complete frame.
REF_EVENTS = {"issue", "import", "send", "recv", "relay", "array",
              "field_read", "field_write", "owner_read", "owner_write"}
UINT64_MAX = (1 << 64) - 1  # Native diagnostic counters saturate at this value.
STYXRPC_FIELDS = {  # Required counters and duration groups for each StyxRPC record.
    "NATIVEVM_OPCODE": (("opcode", "count"), ()),
    "NATIVEVM_FUNCTION": (("site", "calls", "total_ns", "max_ns"), ()),
    "NATIVEVM_FUNCTION_DROPS": (("count",), ()),
    "NATIVESTYXRPC_CALL": (("id", "elapsed_ns"), ()),
    "NATIVESTYXRPC_REF": (("slot", "index", "count", "result"), ()),
    "NATIVESTYXRPC_SERVER": (("turns",), ("wait", "dispatch", "owner_io")),
    "NATIVESTYXRPC_NAMED": (
        ("names", "participants", "queued_frames", "waiting_senders", "waiting_receivers",
         "cells", "cell_holds", "carrier_tickets", "requests", "rejected", "sends", "receives",
         "sent_bytes", "received_bytes", "abandoned"),
        ("send_wait", "recv_wait"),
    ),
}
STYXRPC_SCHEMA = "styxrpc-observation-v1"  # Source-attributed records with duration summaries.


# EN: Borrow text, return independent records/errors. Preserve field values as strings
# so uint64 counters survive JSON consumers. Invalid records publish no partial fields.
# No target execution, pointer dereference or coherent live snapshot is implied.
# RU: Borrow text, вернуть independent records/errors. Значения остаются strings,
# чтобы uint64 counters сохранялись в JSON consumers. Invalid records не публикуют
# partial fields. Target execution, pointer dereference и coherent live snapshot не выполняются.
def parse(text):
    records = []
    errors = []
    for number, line in enumerate(text.splitlines(), 1):
        tokens = line.split()
        if not tokens:
            continue
        if tokens[0].startswith("instructions="):
            tag, body = "RUNTIME_TOTALS", tokens
        elif TAG.fullmatch(tokens[0]):
            tag, body = tokens[0], tokens[1:]
        else:
            continue
        fields = {}
        labels = []
        problem = None
        for token in body:
            if "=" not in token:
                labels.append(token)
                continue
            key, value = token.split("=", 1)
            if not KEY.fullmatch(key) or not value or key in fields:
                problem = "invalid or duplicate field: " + key
                break
            fields[key] = value
        if problem or not fields:
            errors.append({"line": number, "tag": tag, "error": problem or "missing fields"})
        else:
            records.append({"line": number, "tag": tag, "labels": labels, "fields": fields})
    return {
        "schema": "disvm-runtime-observation-v1",
        "source": "diagnostic-report",
        "coherent_live_snapshot": False,
        "complete": not errors,
        "records": records,
        "errors": errors,
    }


# EN: Validate and summarize one inclusive time interval group using integers.
# RU: Проверить и свести длительности с вложенными вызовами в целых числах.
def _duration(samples, total, maximum, group):
    if maximum > total or total > samples * maximum:
        raise ValueError("inconsistent duration: " + group)
    mean = str(total // samples) if 0 < samples < UINT64_MAX and total < UINT64_MAX else None
    return {"samples": str(samples), "total_ns": str(total),
            "max_ns": str(maximum), "mean_ns": mean}


# EN: Validate one StyxRPC record and return its detached duration summary.
# Raise ValueError for missing or invalid fields. Keep counts exact in JSON.
# RU: Проверить запись StyxRPC и вернуть отдельную сводку длительностей.
# При пропущенных или неверных полях вызвать ValueError. Сохранить точность в JSON.
def _styxrpc_durations(record):
    counters, groups = STYXRPC_FIELDS[record["tag"]]
    fields = record["fields"]
    if record["labels"]:
        raise ValueError("unexpected label: " + record["labels"][0])
    if "engine" not in fields:
        raise ValueError("missing field: engine")
    suffixes = ("samples", "ns", "max_ns")
    numbers = {}
    for key in (*counters, *(f"{group}_{suffix}" for group in groups for suffix in suffixes)):
        if key not in fields:
            raise ValueError("missing field: " + key)
        value = fields[key]
        digits = value.lstrip("0") or "0"
        if not value.isascii() or not value.isdecimal() or len(digits) > 20 or int(digits) > UINT64_MAX:
            raise ValueError("invalid uint64 field: " + key)
        numbers[key] = int(digits)

    if record["tag"] == "NATIVESTYXRPC_CALL":
        if not numbers["id"] or fields.get("kind") not in ("scalar", "managed", "graph", "channel"):
            raise ValueError("invalid RPC call identifier or kind")
        if fields.get("outcome") not in ("ok", "error", "remote_error", "not_sent", "uncertain",
                                         "cancelled", "cancelled_uncertain"):
            raise ValueError("invalid RPC outcome")
    if record["tag"] == "NATIVEVM_OPCODE":
        engines = {"flashvm": ("interpreter", "jit"),
                   "disvm": ("interpreter", "jit", "translated", "shared")}
        if (fields["engine"] not in engines.get(fields.get("vm"), ()) or
                numbers["opcode"] > 255 or not numbers["count"]):
            raise ValueError("invalid VM opcode, execution path or count")

    tag = record["tag"]
    if tag == "NATIVESTYXRPC_REF":
        if (fields.get("event") not in REF_EVENTS or
                any(not REF_ID.fullmatch(fields.get(key, "")) for key in ("key", "related", "frame")) or
                numbers["slot"] > 255 or numbers["index"] >= 1 << 32 or numbers["count"] >= 1 << 32 or
                numbers["result"] > 1):
            raise ValueError("invalid live reference event")
    if tag in ("NATIVESTYXRPC_CALL", "NATIVEVM_FUNCTION"):
        if any(not ENCODED_NAME.fullmatch(fields.get(label, "")) for label in ("module", "function")):
            raise ValueError("invalid module or function identifier")
    if tag in ("NATIVEVM_FUNCTION", "NATIVEVM_FUNCTION_DROPS"):
        count = numbers.get("calls", numbers.get("count"))
        if fields["engine"] not in ("flashvm", "disvm") or not count:
            raise ValueError("invalid function profile engine or count")

    durations = {}
    if tag == "NATIVEVM_FUNCTION":
        durations["call"] = _duration(numbers["calls"], numbers["total_ns"], numbers["max_ns"], "call")
    for group in groups:
        samples, total, maximum = (numbers[f"{group}_{suffix}"] for suffix in suffixes)
        durations[group] = _duration(samples, total, maximum, group)
    return durations


# EN: Borrow one capture and its source label. Keep valid StyxRPC records and
# source-attributed errors, including a capture with no recognized StyxRPC records.
# RU: Прочитать один отчёт и его метку источника. Сохранить корректные записи
# StyxRPC и ошибки с источником, включая отчёт без известных записей StyxRPC.
def parse_styxrpc(text, source="<stdin>"):
    parsed = parse(text)
    records = []
    errors = [{**error, "source": source} for error in parsed["errors"] if error["tag"] in STYXRPC_FIELDS]
    for record in parsed["records"]:
        if record["tag"] not in STYXRPC_FIELDS:
            continue
        try:
            durations = _styxrpc_durations(record)
        except ValueError as problem:
            errors.append({"source": source, "line": record["line"], "tag": record["tag"],
                           "error": str(problem)})
        else:
            records.append({**record, "source": source, "durations": durations})
    if not records and not errors:
        errors.append({"source": source, "line": None, "tag": None, "error": "no StyxRPC records"})
    errors.sort(key=lambda error: error["line"] or 0)
    return {"schema": STYXRPC_SCHEMA, "complete": not errors, "records": records, "errors": errors}


# EN: Aggregate caller timing rows from each source by target and call kind.
# RU: Свести замеры клиента из каждого источника по цели и виду вызова.
def calls_by_function(records):
    totals = {}
    for row in records:
        if row["tag"] != "NATIVESTYXRPC_CALL":
            continue
        fields = row["fields"]
        key = (row["source"], fields["engine"], fields["module"], fields["function"], fields["kind"])
        count, total, maximum, outcomes = totals.get(key, (0, 0, 0, {}))
        elapsed = int(fields["elapsed_ns"])
        outcome = fields["outcome"]
        outcomes[outcome] = outcomes.get(outcome, 0) + 1
        totals[key] = min(count + 1, UINT64_MAX), min(total + elapsed, UINT64_MAX), max(elapsed, maximum), outcomes
    result = []
    for (source, engine, module, function, kind), (count, total, maximum, outcomes) in totals.items():
        result.append({"source": source, "engine": engine, "module": module, "function": function,
                       "kind": kind, **_duration(count, total, maximum, "RPC"),
                       "outcomes": {name: str(hits) for name, hits in outcomes.items()}})
    return sorted(result, key=lambda row: int(row["total_ns"]), reverse=True)


# EN: Summarize validated guest timings per capture, VM and code site.
# Keep capture boundaries and use site to distinguish unnamed or overloaded functions.
# RU: Свести проверенные замеры по источнику, VM и позиции в коде.
# Сохранить границы журналов и различать одноимённые и безымянные функции.
def guest_functions(records):
    totals = {}
    for row in records:
        if row["tag"] != "NATIVEVM_FUNCTION":
            continue
        fields = row["fields"]
        key = (row["source"], fields["engine"], fields["module"], fields["function"], int(fields["site"]))
        samples, total, maximum = totals.get(key, (0, 0, 0))
        timing = row["durations"]["call"]
        totals[key] = (min(samples + int(timing["samples"]), UINT64_MAX),
                       min(total + int(timing["total_ns"]), UINT64_MAX),
                       max(maximum, int(timing["max_ns"])))

    result = []
    for (source, engine, module, function, site), (samples, total, maximum) in totals.items():
        result.append({"source": source, "engine": engine, "module": module,
                       "function": function, "site": str(site),
                       **_duration(samples, total, maximum, "guest function")})
    return sorted(result, key=lambda row: int(row["total_ns"]), reverse=True)


# EN: Group associated events and retain the upstream and frame fingerprints.
# RU: Сгруппировать связанные события с отпечатками исходных ссылок и кадров.
def reference_traces(records):
    traces = {}
    for row in records:
        if row["tag"] == "NATIVESTYXRPC_REF":
            fields = row["fields"]
            traces.setdefault(fields["key"], []).append({
                **fields, "source": row["source"], "line": row["line"]})
    return traces


# EN/RU: Read UTF-8 report path or stdin; emit JSON and fail explicitly on malformed diagnostic records.
# Читать UTF-8 report path либо stdin; выдать JSON и explicit failure для malformed diagnostic records.
def main():
    parser = argparse.ArgumentParser(description="Read native diagnostic reports")
    parser.add_argument("--styxrpc", action="store_true", help="validate and summarize StyxRPC reports")
    parser.add_argument("reports", nargs="*", metavar="report", help="UTF-8 reports; omit to read stdin")
    args = parser.parse_args()
    if args.styxrpc:
        result = {"schema": STYXRPC_SCHEMA, "records": [], "errors": []}
        for path in args.reports or [None]:
            source = path if path is not None else "<stdin>"
            try:
                capture = Path(path).read_text(encoding="utf-8") if path is not None else sys.stdin.read()
            except (OSError, UnicodeError) as problem:
                result["errors"].append({"source": source, "line": None, "tag": None, "error": str(problem)})
            else:
                parsed = parse_styxrpc(capture, source)
                result["records"].extend(parsed["records"])
                result["errors"].extend(parsed["errors"])
        result["complete"] = not result["errors"]
        result["calls_by_function"] = calls_by_function(result["records"])
        result["guest_functions"] = guest_functions(result["records"])
        result["reference_traces"] = reference_traces(result["records"])
    else:
        if len(args.reports) > 1:
            parser.error("multiple reports require --styxrpc")
        capture = Path(args.reports[0]).read_text(encoding="utf-8") if args.reports else sys.stdin.read()
        result = parse(capture)
    json.dump(result, sys.stdout, ensure_ascii=False, indent=2)
    sys.stdout.write("\n")
    return 0 if result["complete"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
