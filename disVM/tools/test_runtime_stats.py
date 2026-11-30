# Copyright (c) 2026 bhgv
# EN: Verify report precision, repeated entity records and refusal of malformed fields.
# RU: Проверить report precision, repeated entity records и отказ malformed fields.
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from runtime_stats import calls_by_function, guest_functions, parse, parse_styxrpc

SERVER = (  # Two wait samples with a non-integral mean and an unused owner I/O group.
    "NATIVESTYXRPC_SERVER engine=flashvm turns=18446744073709551615 "
    "wait_samples=2 wait_ns=9007199254740995 wait_max_ns=9007199254740993 "
    "dispatch_samples=1 dispatch_ns=19 dispatch_max_ns=19 "
    "owner_io_samples=0 owner_io_ns=0 owner_io_max_ns=0"
)
NAMED = (  # Completed rendezvous and a drained registry from the same engine.
    "NATIVESTYXRPC_NAMED engine=flashvm names=0 participants=0 queued_frames=0 waiting_senders=0 "
    "waiting_receivers=0 cells=0 cell_holds=0 carrier_tickets=0 requests=3 rejected=0 sends=1 "
    "receives=1 sent_bytes=8 received_bytes=8 abandoned=1 send_wait_samples=1 send_wait_ns=5 "
    "send_wait_max_ns=5 recv_wait_samples=0 recv_wait_ns=0 recv_wait_max_ns=0"
)


# EN/RU: Independent report cases preserve raw identity/counters without claiming live coherence.
# Independent report cases сохраняют raw identity/counters без заявления live coherence.
class ReportTests(unittest.TestCase):

    # EN/RU: Compare owned observations; fail explicitly without Python assert.
    # Сравнить owned observations; explicit failure без Python assert.
    def check_equal(self, actual, expected):
        if actual != expected:
            self.fail(repr(actual) + " != " + repr(expected))

    # EN/RU: Require false observation metadata; fail explicitly on contradictory claims.
    # Требовать false observation metadata; explicit failure при contradictory claims.
    def check_false(self, value):
        if value:
            self.fail("unexpected true observation")

    # EN/RU: Preserve uint64 values and repeated worker identities; ignore application output.
    # Сохранить uint64 values и repeated worker identities; игнорировать application output.
    def test_precision_and_entities(self):
        result = parse(
            "application text\nNATIVEWORKERS_THREAD id=1 turns=18446744073709551615\nNATIVEWORKERS_THREAD id=2 turns=0\nPROXYGC tokens=3\ninstructions=42 gc_runs=0\n"
        )
        self.check_equal(len(result["records"]), 4)
        self.check_equal(result["records"][0]["fields"]["turns"], "18446744073709551615")
        self.check_false(result["coherent_live_snapshot"])

    # EN/RU: Malformed records publish no subset; valid subsequent records remain identified.
    # Malformed records не публикуют subset; valid subsequent records сохраняют identity.
    def test_malformed_record(self):
        result = parse("PROXYGC tokens=1 tokens=2\nNATIVEGC workers=3\n")
        self.check_false(result["complete"])
        self.check_equal(result["errors"][0]["line"], 1)
        self.check_equal([r["tag"] for r in result["records"]], ["NATIVEGC"])

    # EN/RU: Preserve event labels and unfamiliar diagnostic families for future adapters.
    # Сохранить event labels и unfamiliar diagnostic families для будущих adapters.
    def test_events(self):
        result = parse("NATIVEGUEST retired pid=7 thread=99\nPROXYFUTURE owners=4\n")
        self.check_equal(result["records"][0]["labels"], ["retired"])
        self.check_equal(result["records"][1]["tag"], "PROXYFUTURE")

    # EN: Keep both record families and round a precise large duration without floats.
    # RU: Сохранить оба семейства записей и округлить большую длительность без float.
    def test_styxrpc_summary(self):
        revised = SERVER.replace("wait_samples=2 wait_ns=9007199254740995 wait_max_ns=9007199254740993",
                                 "wait_samples=2 wait_ns=18446744073709551615 wait_max_ns=9223372036854775808")
        result = parse_styxrpc(f"application text\n{SERVER}\n{NAMED}\n{revised}\n", "paired.log")
        server, named, saturated = result["records"]
        self.check_equal(result["complete"], True)
        self.check_equal([record["line"] for record in result["records"]], [2, 3, 4])
        self.check_equal([record["source"] for record in result["records"]], ["paired.log"] * 3)
        self.check_equal(server["fields"]["turns"], "18446744073709551615")
        self.check_equal(server["durations"]["wait"], {"samples": "2", "total_ns": "9007199254740995",
                                                       "max_ns": "9007199254740993", "mean_ns": "4503599627370497"})
        self.check_equal(server["durations"]["owner_io"]["mean_ns"], None)
        self.check_equal(named["durations"]["send_wait"]["mean_ns"], "5")
        self.check_equal(saturated["durations"]["wait"]["mean_ns"], None)

    # EN: Reject short, inconsistent and duplicate records while retaining valid rows.
    # RU: Отклонить короткие, несогласованные и повторные поля, сохранив корректные строки.
    def test_styxrpc_malformed_records(self):
        invalid = SERVER.replace("owner_io_samples=0", "owner_io_samples=1").replace("owner_io_ns=0", "owner_io_ns=1")
        result = parse_styxrpc(f"{SERVER.rsplit(' ', 1)[0]}\n{invalid}\n{NAMED} cells=2\n{NAMED}\n", "bad.log")
        self.check_false(result["complete"])
        self.check_equal([record["line"] for record in result["records"]], [4])
        self.check_equal([(error["source"], error["line"], error["error"]) for error in result["errors"]], [
            ("bad.log", 1, "missing field: owner_io_max_ns"),
            ("bad.log", 2, "inconsistent duration: owner_io"),
            ("bad.log", 3, "invalid or duplicate field: cells"),
        ])

    # EN: Reject native counters outside the unsigned 64-bit decimal encoding.
    # RU: Отклонить нативные счётчики вне беззнакового десятичного представления uint64.
    def test_styxrpc_uint64_range(self):
        for invalid in ("oops", "-1", "+1", "٢", "18446744073709551616", "9" * 25):
            with self.subTest(invalid=invalid):
                result = parse_styxrpc(SERVER.replace("turns=18446744073709551615", f"turns={invalid}"))
                self.check_false(result["complete"])
                self.check_equal(result["records"], [])
                self.check_equal(result["errors"][0]["error"], "invalid uint64 field: turns")

    # EN: Keep both new record families and reject malformed outcomes and opcodes.
    # RU: Сохранить оба новых отчёта и отклонить неверные исходы и коды операций.
    def test_call_and_vm_profiles(self):
        call = "NATIVESTYXRPC_CALL engine=sdk id=1 kind=scalar outcome=ok elapsed_ns=9007199254740993 module=some%20image function=add"
        opcode = "NATIVEVM_OPCODE vm=disvm engine=jit opcode=63 count=5"
        bad_call = call.replace("outcome=ok", "outcome=retry")
        bad_opcode = opcode.replace("opcode=63", "opcode=256")
        result = parse_styxrpc(f"{call}\n{bad_call}\n{opcode}\n{bad_opcode}\n", "trace.log")
        self.check_false(result["complete"])
        self.check_equal([item["line"] for item in result["errors"]], [2, 4])
        self.check_equal(result["records"][0]["fields"]["elapsed_ns"], "9007199254740993")
        self.check_equal(result["records"][1]["fields"]["count"], "5")

    # EN: Group two RPC outcomes and validate function timing without rounding counters.
    # RU: Сгруппировать два исхода RPC и проверить замер функции без округления.
    def test_function_profiles(self):
        calls = ("NATIVESTYXRPC_CALL engine=sdk kind=scalar module=node.dis function=add")
        summary = ("NATIVEVM_FUNCTION engine=disvm module=node.dis function=add "
                   "site=20 calls=2 total_ns=21 max_ns=11")
        result = parse_styxrpc(f"{calls} id=1 outcome=ok elapsed_ns=16\n"
                               f"{calls} id=2 outcome=remote_error elapsed_ns=5\n{summary}\n")
        self.check_equal(result["complete"], True)
        group, = calls_by_function(result["records"])
        self.check_equal(group["total_ns"], "21")
        self.check_equal(group["outcomes"], {"ok": "1", "remote_error": "1"})
        self.check_equal(result["records"][2]["durations"]["call"]["mean_ns"], "10")
        malformed = parse_styxrpc(summary.replace("max_ns=11", "max_ns=9"))
        self.check_false(malformed["complete"])

    # EN: Preserve timing precision and distinguish function sites and captures.
    # RU: Сохранить точность замеров и различать места функций и журналы.
    def test_guest_function_summary(self):
        row = "NATIVEVM_FUNCTION engine=disvm module=node.dis function=- site=20 calls=2 total_ns=21 max_ns=11"
        faster = row.replace("site=20", "site=21").replace("total_ns=21", "total_ns=18")
        overflow = row.replace("site=20", "site=22").replace(
            "total_ns=21 max_ns=11", "total_ns=18446744073709551615 max_ns=18446744073709551615"
        )
        records = parse_styxrpc("\n".join((row, faster, overflow, row, overflow)), "first")["records"]
        records.extend(parse_styxrpc(row, "second")["records"])
        groups = guest_functions(records)
        self.check_equal([(row["source"], row["site"], row["total_ns"]) for row in groups],
                         [("first", "22", "18446744073709551615"), ("first", "20", "42"),
                          ("second", "20", "21"), ("first", "21", "18")])
        self.check_equal(groups[0]["mean_ns"], None)
        self.check_equal(groups[1]["samples"], "4")
        self.check_equal(groups[1]["max_ns"], "11")

    # EN: Verify CLI source attribution, repeat preservation and failure on a missing report.
    # RU: Проверить метки источника, сохранение повторов и отказ CLI при отсутствии отчёта.
    def test_styxrpc_cli_files(self):
        script = Path(__file__).with_name("runtime_stats.py")
        with TemporaryDirectory() as temporary:
            directory = Path(temporary)
            first = directory / "flash.log"
            second = directory / "dis.log"
            first.write_text(f"{SERVER}\n{SERVER}\n", encoding="utf-8")
            second.write_text(NAMED.replace("engine=flashvm", "engine=disvm"), encoding="utf-8")
            report = subprocess.run((sys.executable, script, "--styxrpc", first, second),
                                    capture_output=True, text=True, timeout=5, check=True)
            result = json.loads(report.stdout)
            self.check_equal([(row["source"], row["line"]) for row in result["records"]],
                             [(str(first), 1), (str(first), 2), (str(second), 1)])
            second.write_text("unrelated application output\n", encoding="utf-8")
            report = subprocess.run((sys.executable, script, "--styxrpc", first, second),
                                    capture_output=True, text=True, timeout=5, check=False)
            result = json.loads(report.stdout)
            self.check_equal(report.returncode, 1)
            self.check_equal(len(result["records"]), 2)
            self.check_equal(result["errors"], [
                {"source": str(second), "line": None, "tag": None, "error": "no StyxRPC records"},
            ])

    # EN: Verify stdin input and retain the generic parser as the default CLI operation.
    # RU: Проверить stdin и сохранить общий разбор как действие CLI по умолчанию.
    def test_styxrpc_cli_stdin(self):
        command = (sys.executable, Path(__file__).with_name("runtime_stats.py"))
        report = subprocess.run((*command, "--styxrpc"), input=SERVER + "\nNATIVEVM_FUNCTION engine=flashvm module=main function=run site=7 calls=1 total_ns=2 max_ns=2\n",
                                capture_output=True, text=True, timeout=5, check=True)
        self.check_equal(json.loads(report.stdout)["records"][0]["source"], "<stdin>")
        self.check_equal(json.loads(report.stdout)["guest_functions"][0]["function"], "run")
        report = subprocess.run(command, input="instructions=9\n", capture_output=True,
                                text=True, timeout=5, check=True)
        self.check_equal(json.loads(report.stdout), parse("instructions=9\n"))


if __name__ == "__main__":
    unittest.main()
