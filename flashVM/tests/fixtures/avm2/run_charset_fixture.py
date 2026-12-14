#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compare stream output with Python's codec mappings in a source-built SWF 9.
Сверить вывод потока с таблицами кодеков Python в SWF 9 из исходника.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

WINDOWS = [(f"windows-{page}", f"cp{page}") for page in (*range(1250, 1259), 874)]
ISO = [(f"iso-8859-{page}", f"iso8859_{page}") for page in (*range(1, 12), 13, 14, 15, 16)]
DOS = [(f"ibm{page}", f"cp{page}") for page in
       (437, 720, 737, 775, 850, 852, 855, 857, 858, 860, 861, 862, 863, 865, 866, 869)]
OTHER = [
    ("us-ascii", "ascii"), ("KOI8-R", "koi8_r"), ("KOI8-U", "koi8_u"),
    ("x-mac-roman", "mac_roman"), ("x-mac-ce", "mac_latin2"), ("x-mac-cyrillic", "mac_cyrillic"),
    ("x-mac-greek", "mac_greek"), ("x-mac-icelandic", "mac_iceland"), ("x-mac-turkish", "mac_turkish"),
    ("ebcdic-cp-us", "cp037"), ("cp500", "cp500"), ("cp1026", "cp1026"),
    ("cp1140", "cp1140"), ("cp875", "cp875"), ("cp273", "cp273"), ("cp424", "cp424"),
]


def quote(text):
    """Make an ASCII-only AS3 UTF-16 literal, including surrogate pairs.
    Записать литерал UTF-16 для AS3 в ASCII, включая суррогатные пары.
    """
    units = text.encode("utf-16-be")
    return '"' + "".join(f"\\u{units[i:i+2].hex()}" for i in range(0, len(units), 2)) + '"'


def probes():
    """Select all literal bytes and all uniquely encodable Unicode units.
    Выбрать все байты и все однозначно кодируемые единицы Unicode.
    """
    raw = bytes(range(256))
    for label, codec in WINDOWS + ISO + DOS + OTHER:
        decoded = raw.decode(codec, "replace")
        stable = bytes(byte for byte, char in enumerate(decoded)
                       if char != "\ufffd" and char.encode(codec) == raw[byte:byte + 1])
        yield label, raw, decoded, stable.decode(codec), stable
    sample = "Я£\0🙂"
    for label, codec, wire in (
        ("utf-8", "utf-8", sample.encode("utf-8-sig")),
        ("utf-16", "utf-16-le", b"\xfe\xff" + sample.encode("utf-16-be")),
        ("utf-16le", "utf-16-le", b"\xff\xfe" + sample.encode("utf-16-le")),
        ("utf-16be", "utf-16-be", b"\xfe\xff" + sample.encode("utf-16-be")),
        ("unrecognized", "utf-8", sample.encode("utf-8")),
    ):
        yield label, wire, sample, sample, sample.encode(codec)


def create_source():
    """Return a SWF document class with a wire and round-trip check per code page.
    Вернуть класс документа SWF с проверками байтов и преобразования для каждой страницы.
    """
    rows = []
    for label, raw, decoded, encodable, encoded in probes():
        rows.append(f'            check("{label}", "{raw.hex()}", {quote(decoded)}, '
                    f'{quote(encodable)}, "{encoded.hex()}");')
    return """package {
    import flash.display.Sprite;
    import flash.errors.EOFError;
    import flash.utils.ByteArray;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;

    public class CharsetMovie extends Sprite {
        public function CharsetMovie() {
%s
            var b:ByteArray = new ByteArray();
            b.writeMultiByte("Я", "WINDOWS_1251");
            b.position = 0;
            try {
                b.readMultiByte(2, "cp1251");
                throw new Error("Missing EOFError");
            } catch (expected:EOFError) {
                if (b.position != 0 || b.readMultiByte(1, "x-cp1251") != "Я") {
                    throw new Error("Failed cursor or alias");
                }
            }
            trace("charset-eof-and-alias|ok");
        }

        private function check(label:String, raw:String, decoded:String, text:String, encoded:String):void {
            var bytes:ByteArray = new ByteArray();
            var input:IDataInput = bytes;
            var output:IDataOutput = bytes;
            var i:int;
            for (i = 0; i < raw.length; i += 2) {
                output.writeByte(parseInt(raw.substr(i, 2), 16));
            }
            bytes.position = 0;
            if (input.readMultiByte(bytes.length, label) !== decoded || input.bytesAvailable != 0) {
                throw new Error("Decode " + label);
            }
            bytes.length = 0;
            output.writeMultiByte(text, label);
            if (bytes.length * 2 != encoded.length || bytes.position != bytes.length) {
                throw new Error("Length " + label);
            }
            bytes.position = 0;
            for (i = 0; i < encoded.length; i += 2) {
                if (input.readUnsignedByte() != parseInt(encoded.substr(i, 2), 16)) {
                    throw new Error("Encode " + label + " at " + i);
                }
            }
            trace(label + "|ok");
        }
    }
}
""" % "\n".join(rows)


def run(compile_tool, playerglobal, runner):
    """Build the probes with Flex and verify the trace in both VM engines.
    Собрать проверки с Flex и сверить трассу в обоих движках VM.
    """
    with TemporaryDirectory(prefix="flashvm-charset-") as directory:
        work = Path(directory)
        config = work / "flex.xml"
        config.write_text('<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n')
        source = work / "CharsetMovie.as"
        source.write_text(create_source(), encoding="utf-8")
        expected = work / "expected.txt"
        expected.write_text("".join(f"{row[0]}|ok\n" for row in probes()) + "charset-eof-and-alias|ok\n")
        for optimize in ("false", "true"):
            movie = work / "CharsetMovie.swf"
            subprocess.run(
                [compile_tool, "-load-config=" + str(config), "-compiler.external-library-path=" + str(playerglobal),
                 "-target-player=9.0.0", "-swf-version=9", "-compiler.optimize=" + optimize,
                 "-compiler.omit-trace-statements=false", "-compiler.compress=false",
                 "-compiler.debug=false", "-output=" + str(movie), source], check=True, timeout=60,
            )
            subprocess.run([*runner, "--reference", movie, expected, "1"], check=True, timeout=60)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mxmlc", type=Path, required=True)
    parser.add_argument("--playerglobal", type=Path, required=True)
    parser.add_argument("runner", nargs="+")
    args = parser.parse_args()
    run(args.mxmlc.resolve(), args.playerglobal.resolve(), args.runner)
