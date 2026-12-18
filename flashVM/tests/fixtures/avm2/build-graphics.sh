#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Compile selected AVM2 fixtures or the entire corpus into the output directory.
# RU: Собрать выбранные проверки AVM2 или весь корпус в выходной каталог.
set -eu

if [ "$#" -lt 1 ]; then
    echo "Usage: build-graphics.sh OUTPUT_DIR [MOVIE ...]" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
playerglobal=${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}
PLAYERGLOBAL_HOME=$(cd "$playerglobal" && pwd)
export PLAYERGLOBAL_HOME
mkdir -p "$1"
output=$(cd "$1" && pwd)
shift
cd "$(dirname "$0")"

movies="Graphics ArrayInheritance SealedArray ArrayMutation PropertyEnumeration PropertyReceiver PrototypeMembership \
             DisplayOptions Player9Definitions GeometryMethods GeometryEdges Transform Player9Library Player9FilterMembers Player9PrimitiveMembers Player9ClassLengths Player9Constructors \
             Player9StageMembers Player9Fullscreen Player9Viewport StageRender StageFrameRate Player9ButtonMenu Player9URLRequest \
             Player9TextFormat Player9Host Player9HostPolicy Player9SystemCommands Player9MovieSecurity Player9Capabilities Player9Services Player9XMLTree Player9DataInterfaces \
             Player9SharedObject Player9SharedObjectEncoding Player9ValueMembers Player9SceneMembers Player9Files URLStreamStyx \
             Player9DisplayContract Player9Local Player9Devices Player9Stream Player9VideoPolicy Player9StreamTracks Player9Audio Player9Spectrum Player9SpectrumDesktop Player9Remoting Player9RemoteShared Player9Publication \
             Player9MediaAMF Player9SnapshotColor VideoSizing Player9Proxy Player9Weak Player9Optional Order Timeline Playhead \
             BroadcastOrder WrapPlayback SeekPlacement NamedPlacement RemovalReentry LateSeek Scenes Events \
             DispatcherTarget EventSubclass EventAccessor Input SpriteDrag Focus FocusSameTab FocusReentrant Roll DoubleClick HitArea \
             ScaleGrid ScaleGridPixels Lifecycle AuthoredEvents LoaderEvents Timers Bitmaps Palette Filters Player9TextOptions \
             Number Prototype ClassCast Text TextSelection TextCharacters TextComposition MarkupLayout Player9TextField Xml E4XNamespace E4XSettings E4XTreeEdit E4XSelection \
             E4XOrigin E4XBinding E4XPrototype E4XNamespaceSet E4XListMembers RuntimeGlobal Tab LoaderImage LoaderCodec \
             ByteArray AMF RegExp Date BitmapDissolve"

# EN: Validate every selection before replacing generated fixtures.
# RU: Проверить все выбранные имена перед заменой сгенерированных SWF.
if [ "$#" -eq 0 ]; then
    sh ./build-fonts.sh "$output"
    set -- $movies
fi
for movie do
    case "$movie" in
        ''|*[!A-Za-z0-9]*)
            echo "Invalid fixture name: $movie" >&2
            exit 2
            ;;
    esac
    case " $movies " in
        *" $movie "*) ;;
        *)
            echo "Unknown fixture: $movie" >&2
            exit 2
            ;;
    esac
done

printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/graphics-flex.xml"
for movie do
    for optimize in true false; do
        "$sdk/bin/mxmlc" -load-config="$output/graphics-flex.xml" \
            -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
            -compiler.source-path=. -compiler.optimize="$optimize" \
            -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
            -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
            -output="$output/$movie-$optimize.swf" "demo/${movie}Movie.as"

        # EN: Produce derivatives of the selected SWF with its authored frames or text.
        # RU: Собрать производные выбранного SWF с авторскими кадрами или текстом.
        source="$output/$movie-$optimize.swf"
        case "$movie" in
            LateSeek)
                python3 demo/insert_late_seek_child.py "$source" "$output/LateSeek-authored-$optimize.swf"
                python3 demo/insert_late_seek_child.py "$source" "$output/LateSeek-chained-$optimize.swf" --chained
                ;;
            Playhead)
                python3 demo/insert_playhead_frames.py "$source" "$output/Playhead-labelled-$optimize.swf"
                ;;
            WrapPlayback)
                python3 demo/insert_wrap_child.py "$source" "$output/WrapPlayback-authored-$optimize.swf"
                ;;
            SeekPlacement)
                python3 demo/insert_wrap_child.py "$source" "$output/SeekPlacement-authored-$optimize.swf" --seek
                ;;
            NamedPlacement|RemovalReentry)
                python3 demo/insert_wrap_child.py "$source" "$output/$movie-authored-$optimize.swf" \
                    --seek --child demo.NamedPlacementChild
                ;;
            Player9SnapshotColor|Player9MovieSecurity)
                python3 demo/insert_player9_text.py "$source" "$output/$movie-text-$optimize.swf"
                ;;
            Player9MediaAMF)
                python3 demo/insert_player9_text.py "$source" "$output/Player9MediaAMF-text-$optimize.swf"
                ;;
        esac
    done
done
