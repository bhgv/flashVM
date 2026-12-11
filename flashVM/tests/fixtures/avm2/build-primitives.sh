#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Build the object conversion test movies into an external output directory.
# RU: Собрать тесты преобразований объектов во внешний каталог.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-primitives.sh OUTPUT_DIR" >&2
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

for optimize in true false; do
    "$sdk/bin/mxmlc" -compiler.source-path=. -compiler.optimize="$optimize" \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
        -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
        -output="$output/Primitive-$optimize.swf" demo/PrimitiveMovie.as
done
