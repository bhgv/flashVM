#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile a SWF 9 font library and its Loader client in both Flex modes.
# RU: Собрать библиотеку шрифтов SWF 9 и её клиент Loader в двух режимах Flex.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-fonts.sh OUTPUT_DIR" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
playerglobal=${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}
playerglobal=$(cd "$playerglobal" && pwd)
mkdir -p "$1"
output=$(cd "$1" && pwd)
cd "$(dirname "$0")"
source=$(pwd)
workspace="$output/font-source"
mkdir -p "$workspace/fixtures/avm2"
cp -R demo font-support "$workspace/fixtures/avm2/"
python3 "$source/../../../scripts/generate_test_font.py" --output "$workspace/fixtures"
cd "$workspace/fixtures/avm2"

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/fonts-flex.xml"
for movie in Font FontLibrary; do
    for optimize in true false; do
        "$sdk/bin/mxmlc" -load-config="$output/fonts-flex.xml" \
            -compiler.external-library-path="$playerglobal/9.0/playerglobal.swc" \
            -compiler.source-path=.,font-support -compiler.optimize="$optimize" \
            -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
            -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
            -output="$output/$movie-$optimize.swf" "demo/${movie}Movie.as"
    done
done
