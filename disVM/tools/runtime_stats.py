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
KEY = re.compile(r"[A-Za-z_][A-Za-z0-9_]*\Z")  # Stable field names, not expressions.
UINT64_MAX = (1 << 64) - 1  # Native diagnostic counters saturate at this value.
STYXRPC_FIELDS = {  # Required counters and duration groups for each StyxRPC record.
    "NATIVEVM_OPCODE": (("opcode", "count"), ()),
    "NATIVESTYXRPC_CALL": (("id", "elapsed_ns"), ()),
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

    durations = {}
    for group in groups:
        samples, total, maximum = (numbers[f"{group}_{suffix}"] for suffix in suffixes)
        if maximum > total or total > samples * maximum:
            raise ValueError("inconsistent duration: " + group)
        mean = str(total // samples) if 0 < samples < UINT64_MAX and total < UINT64_MAX else None
        durations[group] = {"samples": str(samples), "total_ns": str(total),
                            "max_ns": str(maximum), "mean_ns": mean}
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
