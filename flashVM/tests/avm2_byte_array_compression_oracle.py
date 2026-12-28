# Copyright (c) 2026 bhgv
# EN: Independently decode guest-created LZMA-alone bytes with Python/liblzma.
# RU: Независимо декодировать созданные гостем байты LZMA-alone через Python/liblzma.
import lzma
import pathlib
import subprocess
import sys
import tempfile


def main():
    """EN: Run the supplied ABC test and verify its exported file.
    RU: Запустить заданный тест ABC и проверить экспортированный файл."""
    if len(sys.argv) != 2:
        print("usage: avm2_byte_array_compression_oracle.py RUNNER", file=sys.stderr)
        return 2
    expected = b"FlashVM: LZMA and raw DEFLATE. " + bytes(range(32)) + b"/" * 64
    with tempfile.TemporaryDirectory() as directory:
        path = pathlib.Path(directory) / "encoded.lzma"
        subprocess.run([sys.argv[1], str(path)], check=True)
        coded = path.read_bytes()
        if int.from_bytes(coded[5:13], "little") != len(expected):
            raise ValueError("LZMA-alone length header mismatch")
        decoder = lzma.LZMADecompressor(format=lzma.FORMAT_ALONE)
        actual = decoder.decompress(coded)
        if actual != expected or not decoder.eof or decoder.unused_data:
            raise ValueError("Independent LZMA-alone decode mismatch")
        print("Independent LZMA decode:", len(coded), "->", len(actual), "bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
