#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile interface tests from AS3 with the independent Flex SDK.
# RU: Скомпилировать интерфейсные тесты из AS3 независимым Flex SDK.
set -eu
[ "$#" -eq 1 ] || { echo "usage: $0 OUTPUT" >&2; exit 2; }
source=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
mkdir -p "$1"
output=$(CDPATH='' cd -- "$1" && pwd)
cd "$source"
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK}"
"$FLEX_HOME/bin/compc" -compiler.source-path=stubs -target-player=9.0.0 \
    -swf-version=9 -include-classes flashvm.Channel flashvm.Ref -output="$output/flashvm-types.swc"
"$FLEX_HOME/bin/mxmlc" -compiler.source-path=. -compiler.external-library-path+="$output/flashvm-types.swc" \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.omit-trace-statements=false \
    -compiler.compress=false -static-link-runtime-shared-libraries=true -output="$output/CellMovie.swf" bridge/CellMovie.as
