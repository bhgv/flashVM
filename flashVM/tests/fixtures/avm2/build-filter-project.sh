#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile a linked SWF 9 project with source locations in both Flex modes.
# RU: Собрать связанный проект SWF 9 с отладочными строками в двух режимах Flex.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-filter-project.sh OUTPUT_DIR" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
PLAYERGLOBAL_HOME=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME
mkdir -p "$1"
output=$(cd "$1" && pwd)
cd "$(dirname "$0")"

for optimize in false true; do
    "$sdk/bin/mxmlc" -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
        -compiler.strict=false -compiler.debug=true -compiler.compress=false \
        -compiler.optimize="$optimize" -compiler.omit-trace-statements=false \
        -static-link-runtime-shared-libraries=true -output="$output/FilterProject-$optimize.swf" demo/FilterProject.as
done
