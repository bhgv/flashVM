# Copyright (c) 2026 bhgv
"""Benchmark a mounted DisVM exchange. / Замер смонтированного порта DisVM."""
import argparse
import ipaddress
import json
import math
import os
from pathlib import Path
import platform
import selectors
import statistics
import subprocess
import sys
import tempfile

PROFILES = ("base", "adaptive")  # Same message schema with different invitation policy.
MODES = ("interpreter", "jit")   # Actual VM launch modes.
SOURCE = Path(__file__).with_name("guest.b").resolve()  # Compiled once per invocation.


# EN: Reject zero or negative counts while parsing the run arguments.
# RU: Отклонить нулевые и отрицательные значения при разборе аргументов.
def positive(text):
    value = int(text)
    if value <= 0:
        raise argparse.ArgumentTypeError("expected a positive integer")
    return value


# EN: Compile the same workload before starting any measured connection.
# RU: Скомпилировать одну и ту же нагрузку до запуска измеряемых соединений.
def compile_guest(args, directory):
    image = directory / "lanes-bench.dis"
    subprocess.run(
        [args.limbo, "-I", args.source / "upstream/module", "-I", args.source / "module",
         "-o", image, SOURCE],
        check=True, timeout=args.timeout,
    )
    return image


# EN: Select the nearest-rank percentile in local guest millisecond samples.
# RU: Вычислить процентиль ближайшего ранга для выборок в миллисекундах гостя.
def percentile(samples, fraction):
    return sorted(samples)[math.ceil(len(samples) * fraction) - 1]


# EN: Parse guest measurements only after successful full data validation and closure.
# RU: Прочитать замеры после успешной сверки всех данных и закрытия.
def guest_report(output, mode, profile):
    lines = output.splitlines()
    report = [line.split()[1:] for line in lines if line.startswith("MEASURE ")]
    idle = [int(line.split()[1]) for line in lines if line.startswith("IDLE ")]
    loaded = [int(line.split()[1]) for line in lines if line.startswith("LOADED ")]
    if len(report) != 1 or len(report[0]) != 5:
        raise RuntimeError(f"missing guest measurements\n{output}")
    records, payload, probes, elapsed, windows = map(int, report[0])
    if (len(idle) != 32 or len(loaded) != windows or probes != 4 + len(idle) + len(loaded)
            or not records or not payload or elapsed <= 0 or min(idle + loaded) < 0):
        raise RuntimeError(f"incomplete guest measurements\n{output}")
    return {
        "mode": mode, "profile": profile, "data_records": records, "payload_bytes_one_direction": records * payload,
        "probes_including_warmup": probes, "elapsed_ms": elapsed,
        "echo_goodput_mib_s": 2 * records * payload * 1000 / (elapsed * 1024 ** 2),
        "idle_ms": idle, "loaded_ms": loaded,
        "idle_p50_ms": percentile(idle, 0.50), "idle_p95_ms": percentile(idle, 0.95),
        "loaded_p50_ms": percentile(loaded, 0.50), "loaded_p95_ms": percentile(loaded, 0.95),
    }


# EN: Start a real TCP mount. Inherit only the open key descriptor.
# RU: Запустить настоящий TCP-маунт, передав только открытый дескриптор ключа.
def client(args, image, key, local, remote, port, profile, mode):
    env = dict(os.environ, DVM_UNIBUS_LANES_KEY_FD=str(key.fileno()),
               DVM_UNIBUS_LANES_LOCAL=local, DVM_UNIBUS_LANES_PEER=remote,
               DVM_UNIBUS_LANES_TAGS="65536,65537", DVM_UNIBUS_LANES_MAX="2",
               DVM_UNIBUS_LANES_MODE=profile)
    result = subprocess.run(
        [args.runtime, "--styx-mount-tcp", remote, str(port), "--at", "/rpc", "--",
         "--native-spawn", "--jit" if mode == "jit" else "--no-jit", image.name],
        pass_fds=(key.fileno(),), cwd=image.parent, env=env, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=args.timeout,
    )
    if result.returncode:
        raise RuntimeError(f"DisVM exited {result.returncode}\n{result.stdout}")
    return guest_report(result.stdout, mode, profile)


# EN: Return the command for one provider and its already-open key descriptor.
# RU: Сформировать команду провайдера с уже открытым дескриптором ключа.
def peer_command(binary, local, remote, port, key, profile):
    return [binary, local, remote, str(port), str(key.fileno()), profile]


# EN: Read a provider's ephemeral bind port, staying within the startup budget.
# RU: Получить временный порт провайдера в пределах времени запуска.
def ready_port(stream, timeout):
    with selectors.DefaultSelector() as selector:
        selector.register(stream, selectors.EVENT_READ)
        if not selector.select(timeout):
            raise RuntimeError("benchmark provider did not start")
    row = stream.readline().split()
    if len(row) != 2 or row[0] != "READY" or not row[1].isdigit() or not 1 <= int(row[1]) <= 65535:
        raise RuntimeError(f"invalid provider announcement {row!r}")
    return int(row[1])


# EN: Compare independent payload counters and retain actual wire completions.
# RU: Сверить независимые счётчики данных и сохранить фактические завершения TCP.
def verify_peer(output, report):
    lines = [line.split()[1:] for line in output.splitlines() if line.startswith("PEER ")]
    if len(lines) != 1 or len(lines[0]) != 6:
        raise RuntimeError(f"missing provider counters\n{output}")
    records, payload, probes, from_dis, to_dis, aborts = map(int, lines[0])
    if ((records, payload, probes) != (report["data_records"], report["payload_bytes_one_direction"],
                                      report["probes_including_warmup"])
            or (report["profile"] == "base" and (from_dis or to_dis or aborts))):
        raise RuntimeError(f"provider and guest disagree\n{output}")
    report.update(tcp_batches_from_dis=from_dis, tcp_batches_to_dis=to_dis, observed_aborts=aborts)
    return report


# EN: Run one local TCP trial with a fresh anonymous key file and clean process retirement.
# RU: Выполнить один локальный TCP-замер с новым анонимным файлом ключа и завершением процессов.
def loopback_trial(args, image, profile, mode):
    with tempfile.TemporaryFile() as key:
        key.write(os.urandom(32))
        key.flush()
        command = peer_command(args.provider, "127.0.0.1", "127.0.0.1", 0, key, profile)
        with subprocess.Popen(command, pass_fds=(key.fileno(),), text=True, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT) as peer:
            try:
                port = ready_port(peer.stdout, args.timeout)
                report = client(args, image, key, "127.0.0.1", "127.0.0.1", port, profile, mode)
                output, _ = peer.communicate(timeout=args.timeout)
                if peer.returncode:
                    raise RuntimeError(f"provider exited {peer.returncode}\n{output}")
                return verify_peer(output, report)
            finally:
                if peer.poll() is None:
                    peer.kill()


# EN: Summarize repeated trials by profile and VM mode while preserving raw samples.
# RU: Свести повторы по профилю и режиму VM, сохраняя исходные выборки.
def summarize(reports):
    summary = []
    for mode in MODES:
        for profile in PROFILES:
            group = [run for run in reports if run["mode"] == mode and run["profile"] == profile]
            if not group:
                continue
            idle = [sample for run in group for sample in run["idle_ms"]]
            loaded = [sample for run in group for sample in run["loaded_ms"]]
            summary.append({
                "mode": mode, "profile": profile, "trials": len(group),
                "median_echo_goodput_mib_s": statistics.median(run["echo_goodput_mib_s"] for run in group),
                "idle_p50_ms": percentile(idle, 0.50), "idle_p95_ms": percentile(idle, 0.95),
                "loaded_p50_ms": percentile(loaded, 0.50), "loaded_p95_ms": percentile(loaded, 0.95),
                "tcp_batches_from_dis": sum(run["tcp_batches_from_dis"] for run in group),
                "tcp_batches_to_dis": sum(run["tcp_batches_to_dis"] for run in group),
                "observed_aborts": sum(run["observed_aborts"] for run in group),
            })
    return summary


# EN: Parse shared binary paths and separate loopback and two-host modes.
# RU: Разобрать общие пути сборки и отдельные режимы loopback и двух узлов.
def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    loopback = commands.add_parser("loopback")
    run = commands.add_parser("client")
    serve = commands.add_parser("serve")
    for item in (loopback, run):
        for name in ("runtime", "limbo", "source"):
            item.add_argument("--" + name, required=True, type=lambda s: Path(s).resolve())
        item.add_argument("--timeout", type=positive, default=120)
    for item in (loopback, serve):
        item.add_argument("--provider", required=True, type=lambda s: Path(s).resolve())
    for item in (run, serve):
        item.add_argument("--local", required=True, type=lambda s: str(ipaddress.ip_address(s)))
        item.add_argument("--peer", required=True, type=lambda s: str(ipaddress.ip_address(s)))
        item.add_argument("--key-file", required=True, type=Path)
        item.add_argument("--profile", required=True, choices=PROFILES)
    run.add_argument("--port", required=True, type=positive)
    run.add_argument("--mode", choices=MODES, default="interpreter")
    serve.add_argument("--port", type=int, default=0)
    loopback.add_argument("--repeats", type=positive, default=3)
    args = parser.parse_args()
    if hasattr(args, "port") and not 0 <= args.port <= 65535:
        parser.error("--port must be a valid TCP port")
    return args


# EN: Run the chosen endpoint or the complete alternating loopback comparison.
# RU: Запустить выбранную сторону или полное чередующееся сравнение loopback.
def main():
    args = arguments()
    if args.command == "serve":
        with args.key_file.open("rb") as key:
            return subprocess.run(peer_command(args.provider, args.local, args.peer, args.port, key, args.profile),
                                  pass_fds=(key.fileno(),)).returncode
    with tempfile.TemporaryDirectory(prefix="disvm-lanes-bench-") as directory:
        image = compile_guest(args, Path(directory))
        if args.command == "client":
            with args.key_file.open("rb") as key:
                report = client(args, image, key, args.local, args.peer, args.port, args.profile, args.mode)
            print(json.dumps({"layout": "manual", "run": report}, indent=2))
            return 0
        reports = []
        for iteration in range(args.repeats):
            for mode in MODES if iteration % 2 == 0 else MODES[::-1]:
                for profile in PROFILES if iteration % 2 == 0 else PROFILES[::-1]:
                    print(f"Trial {iteration + 1}/{args.repeats} {mode} {profile}", file=sys.stderr)
                    reports.append(loopback_trial(args, image, profile, mode))
        print(json.dumps({"layout": "tcp-loopback", "platform": platform.platform(),
                          "summary": summarize(reports), "runs": reports}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
