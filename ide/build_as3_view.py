# Copyright (c) 2026 bhgv
"""Build the experimental DesktopIDE SWF 9 with the Flex SDK.
Собрать экспериментальное представление DesktopIDE SWF 9 через SDK Flex.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


# EN: Compile into temporary storage and replace the selected asset after success.
# RU: Собрать во временный файл и заменить ресурс после успешной сборки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--mxmlc", type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    source = Path(__file__).resolve().with_name("as3") / "DesktopView.as"
    with TemporaryDirectory(prefix="desktop-as3-", dir=output.parent) as temp:
        movie = Path(temp) / "DesktopView.swf"
        subprocess.run((
            str(args.mxmlc.resolve()), "-target-player=9.0.0", "-swf-version=9",
            "-default-size", "960", "640", "-compiler.compress=false", "-compiler.omit-trace-statements=false",
            "-static-link-runtime-shared-libraries=true", f"-output={movie}", str(source),
        ), check=True)
        movie.replace(output)


if __name__ == "__main__":
    main()
