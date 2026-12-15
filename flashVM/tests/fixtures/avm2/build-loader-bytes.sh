#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Build Loader memory inputs and movies in an external directory.
# RU: Собрать входные данные Loader и фильмы во внешнем каталоге.
set -eu
if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "Usage: build-loader-bytes.sh OUTPUT_DIR [CHILD_SWF]" >&2
    exit 2
fi
project=
if [ "$#" -eq 2 ]; then
    project=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
PLAYERGLOBAL_HOME=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME
mkdir -p "$1"
output=$(cd "$1" && pwd)
cd "$(dirname "$0")"

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/bytes-flex.xml"
compile() {
    "$sdk/bin/mxmlc" -load-config="$output/bytes-flex.xml" \
        -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
        -compiler.source-path=. -compiler.source-path+="$output" -compiler.optimize="$1" \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=true -compiler.compress="$2" \
        -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
        -output="$output/$3" "demo/$4.as"
}
mkdir -p "$output/demo"
for optimize in true false; do
    child=$project
    peer=
    if [ -z "$child" ]; then
        compile "$optimize" "$optimize" "BytesChild-$optimize.swf" LoaderBytesChild
        compile "$optimize" "$optimize" "DomainPeer-$optimize.swf" LoaderDomainPeer
        child="$output/BytesChild-$optimize.swf"
        peer="$output/DomainPeer-$optimize.swf"
    fi
    python3 - "$output" "$child" "$peer" <<'PY'
from pathlib import Path
import struct
import sys
import zlib

output = Path(sys.argv[1])
swf = Path(sys.argv[2]).read_bytes()
peer_hex = Path(sys.argv[3]).read_bytes().hex() if sys.argv[3] else ""

def chunk(name, data):
    return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))

png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 1, 8, 6, 0, 0, 0))
png += chunk(b"IDAT", zlib.compress(bytes((0, 255, 0, 0, 255, 0, 0, 255, 128)))) + chunk(b"IEND", b"")
source = (
    "package demo { public class LoaderBytesData {\n"
    f'public static const swf:String = "{swf.hex()}";\n'
    f'public static const peer:String = "{peer_hex}";\n'
    f'public static const png:String = "{png.hex()}";\n'
    "} }\n"
)
(output / "demo" / "LoaderBytesData.as").write_text(source, encoding="utf-8")
PY
    compile "$optimize" false "LoaderBytes-$optimize.swf" LoaderBytesMovie
    if [ -z "$project" ]; then
        compile "$optimize" false "LoaderDomain-$optimize.swf" LoaderDomainMovie
        compile "$optimize" false "SharedLoaderDomain-$optimize.swf" SharedLoaderDomainMovie
        compile "$optimize" false "LoaderMetadata-$optimize.swf" LoaderMetadataMovie
    fi
done
