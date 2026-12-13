#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Build the static callback fixture and its compile-time API stubs.
# RU: Собрать фильм статического вызова и заглушки API для компилятора.
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ] || { [ "$#" -eq 2 ] && [ "$2" != "--swc" ]; }; then
    echo "Usage: build-static-cell.sh OUTPUT_DIR [--swc]" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
playerglobal=${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}
PLAYERGLOBAL_HOME=$(cd "$playerglobal" && pwd)
export PLAYERGLOBAL_HOME
mkdir -p "$1"
output=$(cd "$1" && pwd)
cd "$(dirname "$0")"

"$sdk/bin/compc" -compiler.source-path=stubs -target-player=9.0.0 -swf-version=9 \
    -include-classes flashvm.Channel flashvm.Ref flashvm.Async flashvm.Task flashvm.TaskResult flashvm.Table \
    -output="$output/static-cell-api.swc"
if [ "$#" -eq 2 ]; then
    printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/static-cell-flex.xml"
    "$sdk/bin/compc" -load-config="$output/static-cell-flex.xml" \
        -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc","$output/static-cell-api.swc" \
        -compiler.source-path=. -include-classes bridge.startCells \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
        -compiler.omit-trace-statements=false -output="$output/StaticCell.swc"
    exit
fi
"$sdk/bin/mxmlc" -compiler.source-path=. -compiler.external-library-path+="$output/static-cell-api.swc" \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
    -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
    -output="$output/StaticCellMovie.swf" bridge/StaticCellMovie.as
