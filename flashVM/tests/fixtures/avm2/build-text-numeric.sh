#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile AVM2 text and numeric fixtures into the caller's output directory.
# RU: Собрать проверки строк и чисел AVM2 в указанный каталог.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-text-numeric.sh OUTPUT_DIR" >&2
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

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/text-numeric-flex.xml"
for optimize in true false; do
    "$sdk/bin/mxmlc" -load-config="$output/text-numeric-flex.xml" \
        -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
        -compiler.source-path=. -compiler.optimize="$optimize" \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
        -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
        -output="$output/TextNumeric-$optimize.swf" demo/TextNumericMovie.as
done
