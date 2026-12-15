#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Build separate Player 9 libraries for a sprite and a typed scoring function.
# RU: Собрать отдельные библиотеки Player 9 для спрайта и типизированной функции оценки.
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ] || { [ "$#" -eq 2 ] && [ "$2" != "--combined" ]; }; then
    echo "Usage: build-swc-art.sh OUTPUT_DIR [--combined]" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
PLAYERGLOBAL_HOME=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME
fixtures=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
output=$(cd "$1" && pwd)
source="$output/swc-art-source"
mkdir -p "$source/art" "$source/mx/core"
cp "$fixtures/project/swc-art/art/"*.as "$source/art/"
cp "$fixtures/project/swc-art/mx/core/MovieClipAsset.as" "$source/mx/core/"
python3 "$fixtures/make_swc_art.py" "$source/art/Tile.swf"

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/art-flex.xml"
interfaces="$output/interface-source"
mkdir -p "$interfaces/rules"
for name in IReading IScore; do
    cp "$fixtures/project/inheritance/$name.as3" "$interfaces/rules/$name.as"
done
"$sdk/bin/compc" -load-config="$output/art-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.source-path="$interfaces" -include-classes rules.IReading rules.IScore \
    -target-player=9.0.0 -swf-version=9 -output="$output/Interfaces.swc"
"$sdk/bin/compc" -load-config="$output/art-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.source-path="$source" -include-classes art.assetScore art.Panel \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -output="$output/Tile.swc"
"$sdk/bin/compc" -load-config="$output/art-flex.xml" \
    -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
    -compiler.external-library-path+="$output/Interfaces.swc" \
    -compiler.source-path="$source" -include-classes art.ruleScore \
    -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
    -output="$output/RuleScore.swc"
if [ "$#" -eq 2 ]; then
    "$sdk/bin/compc" -load-config="$output/art-flex.xml" \
        -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
        -compiler.external-library-path+="$output/Interfaces.swc" \
        -compiler.source-path="$source" -include-classes art.assetScore art.Panel art.ruleScore \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=true \
        -output="$output/CombinedArt.swc"
fi
