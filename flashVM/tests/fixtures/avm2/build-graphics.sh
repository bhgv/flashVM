#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile AVM2 Graphics fixture into the caller's output directory.
# RU: Собрать проверку Graphics AVM2 в указанный каталог.
set -eu

if [ "$#" -ne 1 ]; then
    echo "Usage: build-graphics.sh OUTPUT_DIR" >&2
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

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/graphics-flex.xml"
for movie in Graphics ArrayInheritance SealedArray ArrayMutation PropertyEnumeration PrototypeMembership \
             DisplayOptions Player9Definitions GeometryMethods GeometryEdges Transform Player9Library Player9FilterMembers Player9PrimitiveMembers \
             Player9StageMembers StageRender StageFrameRate Player9ButtonMenu Player9URLRequest \
             Player9TextFormat Player9Host Player9Capabilities Player9Services Player9XMLTree Player9DataInterfaces \
             Player9SharedObject Player9SharedObjectEncoding URLStreamStyx \
             Player9MediaAMF VideoSizing Player9Proxy Player9Weak Player9Optional Order Timeline Playhead \
             BroadcastOrder WrapPlayback SeekPlacement NamedPlacement RemovalReentry LateSeek Scenes Events \
             DispatcherTarget EventSubclass EventAccessor Input SpriteDrag Focus FocusSameTab FocusReentrant Roll DoubleClick HitArea \
             ScaleGrid ScaleGridPixels Lifecycle AuthoredEvents LoaderEvents Timers Bitmaps Palette Filters \
             Number Prototype ClassCast Text TextSelection TextCharacters Player9TextField Xml E4XNamespace E4XSettings E4XTreeEdit E4XSelection \
             E4XOrigin E4XBinding E4XPrototype E4XNamespaceSet E4XListMembers RuntimeGlobal Tab LoaderImage LoaderCodec \
             ByteArray AMF RegExp Date BitmapDissolve; do
    for optimize in true false; do
        "$sdk/bin/mxmlc" -load-config="$output/graphics-flex.xml" \
            -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
            -compiler.source-path=. -compiler.optimize="$optimize" \
            -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
            -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
            -output="$output/$movie-$optimize.swf" "demo/${movie}Movie.as"
    done
done

# EN: Place the authored child on the second frame of the late-seek movies.
# RU: Разместить авторского потомка на втором кадре фильмов для проверки позднего перехода.
for optimize in true false; do
    python3 demo/insert_late_seek_child.py "$output/LateSeek-$optimize.swf" \
        "$output/LateSeek-authored-$optimize.swf"
    python3 demo/insert_late_seek_child.py "$output/LateSeek-$optimize.swf" \
        "$output/LateSeek-chained-$optimize.swf" --chained
done

# EN: Add three labelled frames to the playhead movies.
# RU: Добавить три кадра с метками в фильмы проверки шкалы.
for optimize in true false; do
    python3 demo/insert_playhead_frames.py "$output/Playhead-$optimize.swf" \
        "$output/Playhead-labelled-$optimize.swf"
done

# EN: Place an authored MovieClip on frame two of the wrap and seek fixtures.
# RU: Поместить авторский MovieClip во второй кадр проверок цикла и переходов.
for optimize in true false; do
    python3 demo/insert_wrap_child.py "$output/WrapPlayback-$optimize.swf" \
        "$output/WrapPlayback-authored-$optimize.swf"
    python3 demo/insert_wrap_child.py "$output/SeekPlacement-$optimize.swf" \
        "$output/SeekPlacement-authored-$optimize.swf" --seek
    python3 demo/insert_wrap_child.py "$output/NamedPlacement-$optimize.swf" \
        "$output/NamedPlacement-authored-$optimize.swf" --seek --child demo.NamedPlacementChild
    python3 demo/insert_wrap_child.py "$output/RemovalReentry-$optimize.swf" \
        "$output/RemovalReentry-authored-$optimize.swf" --seek --child demo.NamedPlacementChild
done

# EN: Add the static label to the two Player 9 media fixtures.
# RU: Добавить статическую надпись в обе проверки медиа Player 9.
for optimize in true false; do
    python3 demo/insert_player9_text.py "$output/Player9MediaAMF-$optimize.swf" \
        "$output/Player9MediaAMF-text-$optimize.swf"
done
