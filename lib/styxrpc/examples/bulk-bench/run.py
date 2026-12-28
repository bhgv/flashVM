# Copyright (c) 2026 bhgv
"""Run the dedicated TCP throughput experiment. / Запуск замеров отдельного TCP."""
import argparse
import ipaddress
import json
import math
import os
from pathlib import Path
import platform
import selectors
import subprocess
import tempfile


# EN: Parse a strictly positive decimal value for a count or deadline.
# RU: Прочитать положительное десятичное значение счётчика или срока.
def positive(text):
    if not text.isascii() or not text.isdecimal() or int(text) < 1:
        raise argparse.ArgumentTypeError("expected a positive decimal integer")
    return int(text)


# EN: Configure the same workload on both endpoints. Receiver port zero means auto-bind.
# RU: Настроить одинаковую нагрузку на обеих сторонах. Нулевой порт приёмника выбирается автоматически.
def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="mode", required=True)
    for mode in ("loopback", "send", "recv"):
        command = modes.add_parser(mode)
        command.add_argument("--binary", type=Path, required=True)
        command.add_argument("--bytes", type=positive, required=True)
        command.add_argument("--lanes", type=positive, default=1)
        command.add_argument("--buffer-bytes", type=positive, default=1024 * 1024)
        command.add_argument("--idle-ms", type=positive, default=5000)
        command.add_argument("--timeout", type=positive, default=900)
        if mode != "loopback":
            command.add_argument("--address", type=ipaddress.ip_address, required=True)
            command.add_argument("--port", type=int, required=True)
            command.add_argument("--keys", type=Path, required=True)
    args = parser.parse_args()
    if args.bytes >= 2 ** 64 or args.lanes > args.bytes:
        parser.error("--bytes must fit in uint64 and provide at least one byte per lane")
    if args.mode != "loopback" and not (1 if args.mode == "send" else 0) <= args.port <= 65535:
        parser.error("--port is outside the TCP port range")
    return args


# EN: Build one native command using the inherited open key file descriptor.
# RU: Сформировать нативную команду с унаследованным дескриптором файла ключей.
def command(args, role, address, port, key):
    return [args.binary.resolve(), role, str(address), str(port), str(key.fileno()), str(args.bytes),
            str(args.lanes), str(args.buffer_bytes), str(args.idle_ms)]


# EN: Read the announced real TCP port within the startup deadline.
# RU: Прочитать фактический порт TCP в пределах срока запуска.
def ready_port(stream, timeout):
    with selectors.DefaultSelector() as selector:
        selector.register(stream, selectors.EVENT_READ)
        if not selector.select(timeout):
            raise RuntimeError("receiver did not announce a control port")
    fields = stream.readline().split()
    if len(fields) != 2 or fields[0] != "READY" or not fields[1].isdigit() or not 1 <= int(fields[1]) <= 65535:
        raise RuntimeError("invalid receiver announcement")
    return int(fields[1])


# EN: Parse independent completion counters after the native process has joined all workers.
# RU: Прочитать независимые счётчики завершения после выхода всех работников.
def completion(output, role, expected):
    results = [line.split()[1:] for line in output.splitlines() if line.startswith("RESULT ")]
    if len(results) != 1 or len(results[0]) != 4 or results[0][0] != role:
        raise RuntimeError(f"missing {role} completion\n{output}")
    count, duration, rss = map(int, results[0][1:])
    if count != expected or rss <= 0 or (duration <= 0 if role == "send" else duration != 0):
        raise RuntimeError(f"invalid {role} counters\n{output}")
    return duration, rss


# EN: Calculate a nearest-rank RTT percentile in microseconds on the sender's clock.
# RU: Вычислить процентиль ближайшего ранга в микросекундах по часам отправителя.
def percentile(samples, fraction):
    return sorted(samples)[math.ceil(len(samples) * fraction) - 1] / 1000


# EN: Summarize the confirmed payload and scalar probe samples without discarding raw RTTs.
# RU: Свести подтверждённый объём и скалярные пробы с сохранением исходных задержек.
def summarize(args, sender):
    duration, rss = completion(sender, "send", args.bytes)
    probes = {"idle": [], "loaded": []}
    for line in sender.splitlines():
        if line.startswith("RTT "):
            _, phase, value = line.split()
            probes[phase].append(int(value))
    if len(probes["idle"]) != 32 or not probes["loaded"] or min(probes["idle"] + probes["loaded"]) < 0:
        raise RuntimeError("incomplete or negative RTT samples")
    return {
        "bytes": args.bytes, "lanes": args.lanes, "worker_buffer_bytes": args.buffer_bytes,
        "duration_ns": duration, "goodput_gbit_sec": args.bytes * 8 / duration,
        "sender_hwm_kib": rss, "rtt_ns": probes,
        "rtt_p50_us": {phase: percentile(values, 0.50) for phase, values in probes.items()},
        "rtt_p95_us": {phase: percentile(values, 0.95) for phase, values in probes.items()},
    }


# EN: Run the sender while capturing probe samples and failure diagnostics.
# RU: Запустить отправителя и сохранить скалярные замеры и сообщения об ошибках.
def run_sender(args, address, port, key):
    process = subprocess.run(command(args, "send", address, port, key), pass_fds=(key.fileno(),),
                             timeout=args.timeout, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if process.returncode:
        raise RuntimeError(f"sender failed ({process.returncode})\n{process.stderr.strip()}")
    return summarize(args, process.stdout)


# EN: Run both endpoints as separate processes over TCP loopback, with fresh keys.
# RU: Запустить два отдельных процесса через TCP loopback с новыми ключами.
def loopback(args):
    with tempfile.TemporaryFile() as key:
        for _ in range(args.lanes):
            key.write(os.urandom(32))
        key.flush()
        invocation = command(args, "recv", "127.0.0.1", 0, key)
        with subprocess.Popen(invocation, pass_fds=(key.fileno(),), stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True) as receiver:
            try:
                port = ready_port(receiver.stdout, args.timeout)
                report = run_sender(args, "127.0.0.1", port, key)
                output, _ = receiver.communicate(timeout=args.timeout)
                if receiver.returncode:
                    raise RuntimeError(f"receiver failed ({receiver.returncode})\n{output}")
                _, rss = completion(output, "recv", args.bytes)
                report.update(layout="tcp-loopback", receiver_hwm_kib=rss, platform=platform.platform())
                return report
            finally:
                if receiver.poll() is None:
                    receiver.kill()


# EN: Execute one self-contained trial or one configured endpoint.
# RU: Выполнить локальный прогон или запустить один настроенный конец.
def main():
    args = arguments()
    if args.mode == "loopback":
        report = loopback(args)
    else:
        with args.keys.open("rb") as key:
            if args.mode == "recv":
                return subprocess.run(command(args, "recv", args.address, args.port, key),
                                      pass_fds=(key.fileno(),), timeout=args.timeout).returncode
            report = run_sender(args, args.address, args.port, key)
            report.update(layout="manual", platform=platform.platform())
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
