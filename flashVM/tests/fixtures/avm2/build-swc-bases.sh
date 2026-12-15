#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile a linked class hierarchy into two Flex SWC archives for Player 9.
# RU: Собрать связанную иерархию классов в два архива Flex SWC для Player 9.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-swc-bases.sh OUTPUT_DIR" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
PLAYERGLOBAL_HOME=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME
fixtures=$(cd "$(dirname "$0")" && pwd)
source="$fixtures/project/swc-bases"
mkdir -p "$1"
output=$(cd "$1" && pwd)
printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/bases-flex.xml"

"$sdk/bin/compc" -load-config="$output/bases-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.source-path="$source" -include-classes archive.BinaryRoot archive.IBinaryReading \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -output="$output/BinaryRoot.swc"
"$sdk/bin/compc" -load-config="$output/bases-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.external-library-path+="$output/BinaryRoot.swc" \
    -compiler.source-path="$source" -include-classes archive.BinaryBase archive.IBinaryScore \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -compiler.omit-trace-statements=false \
    -output="$output/BinaryBase.swc"

# EN: Keep the ABI archive external so the linker must use the authored source.
# RU: Оставить архив ABI внешним, чтобы линкер взял класс из исходника.
"$sdk/bin/compc" -load-config="$output/bases-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.source-path="$source" -include-classes mixed.AuthorBase \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -output="$output/AuthorBase.swc"
"$sdk/bin/compc" -load-config="$output/bases-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.external-library-path+="$output/AuthorBase.swc" \
    -compiler.source-path="$source" -include-classes mixed.SourceBacked \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -output="$output/SourceBacked.swc"
