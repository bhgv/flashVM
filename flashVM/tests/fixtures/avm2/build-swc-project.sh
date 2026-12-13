#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Build a Flex code library for the native SWF 9 project acceptance.
# RU: Собрать библиотеку Flex для проверки нативного проекта SWF 9.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-swc-project.sh OUTPUT_DIR" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
playerglobal=${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}
PLAYERGLOBAL_HOME=$(cd "$playerglobal" && pwd)
export PLAYERGLOBAL_HOME
mkdir -p "$1"
output=$(cd "$1" && pwd)
source=$(cd "$(dirname "$0")/project/swc" && pwd)

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/swc-flex.xml"
"$sdk/bin/compc" -load-config="$output/swc-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.source-path="$source" -include-classes measures.unitPrice measures.ForeignRate measures.deliveryFee \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -output="$output/StatefulLibrary.swc"
