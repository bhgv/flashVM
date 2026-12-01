# Copyright (c) 2026 bhgv
# EN: Verify actual NC64 calls and rejection of an incompatible Sys format.
# RU: Проверка реальных вызовов NC64 и отказа при несовместимом формате Sys.
from pathlib import Path
import subprocess
import sys
import tempfile


# EN: Run a producer or consumer and return its combined UTF-8 output.
# RU: Запустить генератор или потребитель и вернуть объединённый вывод UTF-8.
def run(arguments, directory):
    return subprocess.run(arguments, cwd=directory, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, timeout=20)


# EN: Compile a shared fixture with both frontends, run on the chosen native
# dispatch, then prove a type diagnostic leaves published outputs intact.
# RU: Собрать общий пример обоими компиляторами, запустить нативно, затем
# проверить сохранность результатов при диагностике типов.
def main():
    own, bootstrap, vm, sys_module, bridge, build = map(
        lambda value: Path(value).resolve(), sys.argv[1:7])
    mode = sys.argv[7]
    source = Path(__file__).with_suffix(".b").resolve()
    with tempfile.TemporaryDirectory(prefix="own-limbo-", dir=build) as temp:
        directory = Path(temp)
        for name in ("idetabview", "idethumbnails", "idevectorlabels", "idedeskclip"):
            (directory / f"{name}.dis").symlink_to(build / f"{name}.dis")
        (directory / "input.txt").write_bytes(b"abcdef")
        for compiler in (own, bootstrap):
            product = directory / f"{compiler.name}.dis"
            symbols = product.with_suffix(".sbl")
            profile = ["--subset"] if compiler == own else []
            command = [compiler, *profile, "-g", "-I", sys_module, "-I", bridge, "-o", product]
            compiled = run(command + [source], directory)
            if compiled.returncode or not symbols.read_bytes().startswith(b"limbo .sbl 2.1\n"):
                raise RuntimeError(f"{compiler}: {compiled.stdout}")
            result = run([vm, mode, product.name], directory)
            if result.returncode or "Coco/R IDE modules OK\n" not in result.stdout:
                raise RuntimeError(f"{compiler} {mode}: {result.stdout}")
            if compiler == own:
                before = product.read_bytes(), symbols.read_bytes()
                invalid = directory / "invalid.b"
                invalid.write_text(source.read_text().replace('sys->print("Coco/R IDE modules OK\\n")',
                                                              'sys->print("%s", 7)'), encoding="utf-8")
                rejected = run(command + [invalid], directory)
                after = product.read_bytes(), symbols.read_bytes()
                if rejected.returncode != 1 or "incompatible with literal Sys format" not in rejected.stdout:
                    raise RuntimeError(f"invalid format was accepted: {rejected.stdout}")
                if after != before:
                    raise RuntimeError("failed compilation changed published artifacts")

        channel_source = source.with_name("test_own_channel.b")
        channel = directory / "channel.dis"
        compiled = run([own, "--subset", "-g", "-I", sys_module, "-o", channel, channel_source], directory)
        if compiled.returncode:
            raise RuntimeError(compiled.stdout)
        for product, message in ((channel, "Coco/R channels OK"), (build / "console-check.dis", "PASS Dis channels: 42")):
            result = run([vm, mode, product], directory)
            if result.returncode or message not in result.stdout:
                raise RuntimeError(f"{product} {mode}: {result.stdout}")

        for provider_compiler, caller_compiler in ((own, bootstrap), (bootstrap, own)):
            provider = directory / "own-pick.dis"
            client = directory / "pick-client.dis"
            for compiler, product, role in (
                    (provider_compiler, provider, "provider"), (caller_compiler, client, "client")):
                fixture = source.with_name(f"test_own_pick_{role}.b")
                profile = ["--subset"] if compiler == own else []
                compiled = run([compiler, *profile, "-g", "-I", sys_module, "-I", source.parent,
                                "-o", product, fixture], directory)
                if compiled.returncode:
                    raise RuntimeError(f"{compiler}: {compiled.stdout}")
            result = run([vm, mode, client], directory)
            if result.returncode or "Coco/R pick OK" not in result.stdout:
                raise RuntimeError(f"{provider_compiler} provider {mode}: {result.stdout}")


if __name__ == "__main__":
    main()
