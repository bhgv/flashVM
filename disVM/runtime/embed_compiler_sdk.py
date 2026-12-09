# Copyright (c) 2026 bhgv
# EN: Pack the runtime's standard compiler interfaces into a read-only VFS fallback.
# RU: Упаковать стандартные интерфейсы компилятора в неизменяемый резерв VFS.
import argparse
from pathlib import Path


# EN: Later roots replace earlier files exactly as in the installed SDK.
# RU: Более поздние каталоги заменяют ранние файлы как в установленном SDK.
def write_sdk(output, inputs):
    headers = {path.name: path.read_bytes() for path in inputs}
    with output.open("w", encoding="ascii") as result:
        result.write("static const unsigned char compiler_sdk_bytes[] = {\n")
        for _, data in sorted(headers.items()):
            for start in range(0, len(data), 24):
                result.write("    " + ",".join(map(str, data[start:start + 24])) + ",\n")
        result.write("};\nstatic const CompilerHeader compiler_sdk_headers[] = {\n")
        offset = 0
        for name, data in sorted(headers.items()):
            if not name.isascii() or any(char in name for char in '\\"\r\n'):
                raise ValueError(f"unrepresentable SDK entry: {name!r}")
            result.write(f'    {{"{name}", {offset}U, {len(data)}U}},\n')
            offset += len(data)
        result.write("};\n")


# EN: Accept an explicit ordered SDK file list from CMake.
# RU: Принять явный упорядоченный список SDK из CMake.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("inputs", nargs="+", type=Path)
    args = parser.parse_args()
    write_sdk(args.output, args.inputs)


if __name__ == "__main__":
    main()
