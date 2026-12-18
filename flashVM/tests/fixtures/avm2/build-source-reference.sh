#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Rebuild SWF 9 from pinned external sources and keep the independent oracles.
# RU: Собрать SWF 9 из закреплённых внешних исходников с независимыми эталонами.
set -eu

if [ "$#" -lt 2 ] || [ "$#" -gt 3 ]; then
    echo "Usage: build-source-reference.sh PINNED_AVM2_DIRECTORY OUTPUT_DIRECTORY [PINNED_VIDEO_COLORCONVERSION_DIRECTORY]" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
local_fixtures=$(cd "$(dirname "$0")" && pwd)
PLAYERGLOBAL_HOME=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME
fixtures=$(cd "$1" && pwd)
mkdir -p "$2"
output=$(cd "$2" && pwd)
printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/reference-flex.xml"


# EN: Compile an external fixture with its original stage dimensions. A library
# test can use an output-local document wrapper. Optional arguments select the
# source directory and the Flex strict mode.
# RU: Собрать внешний тест с исходными размерами сцены. Для теста-библиотеки
# локальный класс документа вызывает точку входа. Дополнительные аргументы
# задают каталог исходников и строгий режим Flex.
compile_reference() {
    name=$1
    entry=$2
    width=$3
    height=$4
    "$sdk/bin/mxmlc" -load-config="$output/reference-flex.xml" \
        -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
        -compiler.source-path="${5:-"$fixtures/$name"}" -compiler.optimize=true \
        -compiler.strict="${6:-true}" \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
        -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
        -default-size "$width" "$height" -default-background-color 0xFFFFFF \
        -output="$output/$name/Test-v9.swf" "$entry"
}


# EN: Create the Flex document entry with the supplied external test invocation.
# RU: Создать класс документа Flex с указанным вызовом внешней проверки.
write_wrapper() {
    name=$1
    invocation=$2
    mkdir -p "$output/$name"
    cat > "$output/$name/ReferenceRoot.as" <<EOF
// Copyright (c) 2026 bhgv
// EN: Mount the external test on the supplied MovieClip stage.
// RU: Подключить внешний тест к сцене предоставленного MovieClip.
package
{
    import flash.display.MovieClip;
    public class ReferenceRoot extends MovieClip
    {
        // EN: Invoke the unmodified upstream Test. / RU: Вызвать исходный Test.
        public function ReferenceRoot()
        {
            $invocation
        }
    }
}
EOF
}

for fixture in focus_stage focus_root_movie focus_remove focus_events_code bitmapdata_draw_colortransform edittext_paragraph_methods \
               bitmapdata_colortransform_oob flash_media_video_constructor; do
    mkdir -p "$output/$fixture"
done

compile_reference focus_stage "$fixtures/focus_stage/Test.as" 50 50
cp "$fixtures/focus_stage/output.txt" "$output/focus_stage/output.txt"
compile_reference focus_root_movie "$fixtures/focus_root_movie/Test.as" 20 20
cp "$fixtures/focus_root_movie/output.txt" "$output/focus_root_movie/output.txt"
compile_reference focus_remove "$fixtures/focus_remove/Test.as" 50 50
cp "$fixtures/focus_remove/output.txt" "$output/focus_remove/output.txt"
compile_reference focus_events_code "$fixtures/focus_events_code/Test.as" 600 200
cp "$fixtures/focus_events_code/output.txt" "$output/focus_events_code/output.txt"
compile_reference edittext_paragraph_methods "$fixtures/edittext_paragraph_methods/Test.as" 550 400
cp "$fixtures/edittext_paragraph_methods/output.txt" "$output/edittext_paragraph_methods/output.txt"
compile_reference bitmapdata_draw_colortransform "$fixtures/bitmapdata_draw_colortransform/test.as" 500 375
cp "$fixtures/bitmapdata_draw_colortransform/output.expected.png" "$output/bitmapdata_draw_colortransform/"
compile_reference bitmapdata_colortransform_oob "$fixtures/bitmapdata_colortransform_oob/Test.as" 50 50
cp "$fixtures/bitmapdata_colortransform_oob/output.txt" "$output/bitmapdata_colortransform_oob/"
write_wrapper bitmapdata_draw_alpha_erase 'new Test(this);'
compile_reference bitmapdata_draw_alpha_erase "$output/bitmapdata_draw_alpha_erase/ReferenceRoot.as" 550 400
cp "$fixtures/bitmapdata_draw_alpha_erase/output.expected.png" "$output/bitmapdata_draw_alpha_erase/"
cp "$fixtures/bitmapdata_draw_alpha_erase/output.txt" "$output/bitmapdata_draw_alpha_erase/"
write_wrapper bitmapdata_rectangle_rounding 'new Test();'
compile_reference bitmapdata_rectangle_rounding "$output/bitmapdata_rectangle_rounding/ReferenceRoot.as" 50 50
cp "$fixtures/bitmapdata_rectangle_rounding/output.txt" "$output/bitmapdata_rectangle_rounding/"
write_wrapper soundmixer_buffertime 'new Test();'
compile_reference soundmixer_buffertime "$output/soundmixer_buffertime/ReferenceRoot.as" 50 50
cp "$fixtures/soundmixer_buffertime/output.txt" "$output/soundmixer_buffertime/"
write_wrapper try_catch_typed 'new Test();'
compile_reference try_catch_typed "$output/try_catch_typed/ReferenceRoot.as" 550 400

# EN: Keep the independent catches and error message byte for byte. Replace
# the debugger stack with Flash Player 9 release's one null return.
# RU: Сохранить эталонные перехваты и сообщение побайтно. Вместо стека
# отладчика записать единственное значение null для выпуска Flash Player 9.
python3 - "$fixtures/try_catch_typed/output.txt" "$output/try_catch_typed/output.txt" <<'PY'
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_bytes().splitlines(keepends=True)
prefix = b"getDefinitionByName threw: "
if len(source) != 12 or not source[7].startswith(prefix) or source[7][len(prefix):] != source[8]:
    raise SystemExit("Unexpected try_catch_typed reference trace")
Path(sys.argv[2]).write_bytes(b"".join(source[:8]) + b"null\n")
PY

# EN: Keep the independent file-local classes and script. Only the empty
# document class needs a display base for a standalone Flex movie.
# RU: Сохранить внешние классы файла и скрипт. Нативная база нужна пустому
# классу документа, чтобы фильм Flex запускался самостоятельно.
if [ -f "$fixtures/class_supercalls_mismatched/Test.as" ]; then
    name=class_supercalls_mismatched
    mkdir -p "$output/$name"
    python3 - "$fixtures/$name/Test.as" "$output/$name/Test.as" <<'PY'
from pathlib import Path
import sys

source, target = map(Path, sys.argv[1:])
data = source.read_bytes()
declaration = b"public class Test {"
if data.count(declaration) != 1:
    raise SystemExit("Unexpected class_supercalls_mismatched document class")
replacement = b"import flash.display.MovieClip;\n\tpublic class Test extends MovieClip {"
target.write_bytes(data.replace(declaration, replacement))
PY
    compile_reference "$name" "$output/$name/Test.as" 550 400 "$output/$name" false
    cp "$fixtures/$name/output.txt" "$output/$name/output.txt"
fi

# EN: Preserve the decompressed timeline and ABC of each available reference film.
# RU: Сохранить распакованный таймлайн и ABC каждого доступного эталонного фильма.
python3 - "$fixtures" "$output" <<'PY'
from pathlib import Path
import sys
import zlib

fixtures, output = map(Path, sys.argv[1:])
names = (
    "verify_unreachable_exception",
    "getouterscope",
    "with",
    "scope_optimizations",
    "class_init_interpreter_mode",
    "supercalls_coerce",
    "construct_interface",
    "constructprop_method",
    "constructsuper_null",
    "constructprop_dynamic_primitive",
    "getouterscope_two_classobjects",
    "supercall_two_classobjects",
    "class_supercalls_errors",
    "array_enumeration_elements",
    "function_call_arguments_enumerate",
    "object_enumeration",
    "qname_enumeration",
    "namespace_enumeration_order",
    "coerce_return_type_fail",
    "coerce_return_void",
    "int_instanceof",
    "scopes_dont_cache/order-1",
    "scopes_dont_cache/order-2",
    "super_get_call",
    "superinterface_call",
    "superinterface_instanceof",
    "constructors_vs_timeline",
    "movieclip_super_is_symbol",
    "movieclip_next_scene",
    "movieclip_prev_scene",
    "loader_bitmap_transparency",
    "loader_reuse",
)
for name in names:
    source = fixtures / name / "test.swf"
    if not source.is_file():
        continue
    image = source.read_bytes()
    if len(image) < 8 or image[:3] not in (b"FWS", b"CWS") or image[3] < 9:
        raise SystemExit(f"Unexpected SWF header in {source}")
    body = zlib.decompress(image[8:]) if image[:3] == b"CWS" else image[8:]
    if int.from_bytes(image[4:8], "little") != len(body) + 8:
        raise SystemExit(f"Unexpected SWF length in {source}")
    trace = source.with_name("output.txt").read_bytes()
    if name == "class_supercalls_errors":
        # MethodEnv::setsuper in Adobe AVMplus throws #1074 for a const or getter.
        for line in (b"e2", b"e5"):
            expected = line + b": no error\n"
            if trace.count(expected) != 1:
                raise SystemExit(f"Unexpected super assignment oracle for {line!r}")
            trace = trace.replace(expected, line + b": 1074\n")
    target = output / name
    target.mkdir(parents=True, exist_ok=True)
    (target / "Test-v9.swf").write_bytes(b"FWS\x09" + image[4:8] + body)
    (target / "output.txt").write_bytes(trace)
    if name == "loader_bitmap_transparency":
        for asset in ("test.jpg", "test.png", "test_rgba.png"):
            (target / asset).write_bytes(source.with_name(asset).read_bytes())
    if name == "loader_reuse":
        # Preserve the CWS byte count observed by LoaderInfo.
        child = source.with_name("loaded.swf").read_bytes()
        if child[:4] != b"CWS\x11":
            raise SystemExit("Unexpected loader_reuse child header")
        (target / "loaded.swf").write_bytes(child[:3] + b"\x09" + child[4:])
PY

mkdir -p "$output/stage_direct_children"
compile_reference stage_direct_children "$local_fixtures/demo/StageDirectChildren.as" 24 24 "$local_fixtures/demo"
cp "$local_fixtures/demo/stage-direct-children.txt" "$output/stage_direct_children/output.txt"

mkdir -p "$output/bitmapdata_color_matrix_clip"
compile_reference bitmapdata_color_matrix_clip "$local_fixtures/demo/ColorMatrixPixels.as" 24 24 "$local_fixtures/demo"

mkdir -p "$output/bitmapdata_clone_transparency"
compile_reference bitmapdata_clone_transparency "$local_fixtures/demo/BitmapClonePixels.as" 24 24 "$local_fixtures"

mkdir -p "$output/bitmapdata_copychannel_clip"
compile_reference bitmapdata_copychannel_clip "$local_fixtures/demo/BitmapChannelPixels.as" 24 24 "$local_fixtures"

mkdir -p "$output/bitmapdata_scroll_overlap"
compile_reference bitmapdata_scroll_overlap "$local_fixtures/demo/BitmapScrollPixels.as" 24 24 "$local_fixtures"

mkdir -p "$output/bitmapdata_flood_boundaries"
compile_reference bitmapdata_flood_boundaries "$local_fixtures/demo/BitmapFloodPixels.as" 24 24 "$local_fixtures"

# EN: Reuse the exact upstream lines for constructor cases with unchanged SWF 9 behavior.
# RU: Использовать точные строки эталона для случаев с тем же поведением в SWF 9.
video_source="$local_fixtures/demo/VideoConstructorReference.as"
compile_reference flash_media_video_constructor "$video_source" 50 50 "$local_fixtures/demo"
python3 - "$video_source" "$fixtures/flash_media_video_constructor/output.txt" \
    "$output/flash_media_video_constructor/output.txt" <<'PY'
from pathlib import Path
import re
import sys

labels = re.findall(rb'(?:check|report)\("(new Video[^"\n]+)"', Path(sys.argv[1]).read_bytes())
source = Path(sys.argv[2]).read_bytes().splitlines(keepends=True)
if not labels or len(set(labels)) != len(labels):
    raise SystemExit("Expected unique Video constructor trace labels")
expected = []
for label in labels:
    rows = [line for line in source if line.startswith(label + b" -> ") and b" bounds=" not in line]
    if len(rows) != 1:
        raise SystemExit(f"Expected a unique upstream Video constructor trace line for {label!r}")
    expected.append(rows[0])
Path(sys.argv[3]).write_bytes(b"".join(expected))
PY

if [ "$#" -eq 3 ]; then
    python3 "$local_fixtures/build-video-reference.py" "$3" "$output"
fi

# EN: Write expected frames directly from rectangle coordinates and RGBA colors.
# RU: Записать эталонные кадры непосредственно по координатам прямоугольников и цветам RGBA.
python3 - "$output" <<'PY'
from pathlib import Path
import struct
import sys
import zlib

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


# EN: Encode one 24 × 24 reference supplied by a coordinate-to-RGBA function.
# RU: Кодировать один кадр 24 × 24 по функции цвета от координат.
def write_frame(name, pixel):
    rows = (b"\0" + b"".join(bytes(pixel(x, y)) for x in range(24)) for y in range(24))
    header = struct.pack(">IIBBBBB", 24, 24, 8, 6, 0, 0, 0)
    path = Path(sys.argv[1]) / name / "output.expected.png"
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))


# EN: Start with the blue document and paint red only inside the mask.
# RU: Начать с синего документа и нарисовать красный цвет внутри маски.
def stage_mask(x, y):
    return (255, 0, 0, 255) if 4 <= x < 16 and 6 <= y < 18 else (0, 0, 255, 255)


# EN: Use fixed colors for the two clipped stripes, the bitmap, and the stage.
# RU: Использовать фиксированные цвета двух обрезанных полос, растра и сцены.
def color_matrix(x, y):
    if 7 <= x < 13 and 7 <= y < 12:
        return (48, 160, 104, 255) if x < 11 else (176, 255, 0, 255)
    if 4 <= x < 16 and 5 <= y < 15:
        return (16, 32, 48, 255)
    return (255, 255, 255, 255)


write_frame("stage_direct_children", stage_mask)
write_frame("bitmapdata_color_matrix_clip", color_matrix)


# EN: Model the separate edits, the shared cutout pattern and the white stage.
# RU: Вычислить раздельные изменения, общий прозрачный вырез и белый фон сцены.
def cloned_bitmaps(x, y):
    if not 3 <= y < 7 or not (2 <= x < 8 or 12 <= x < 18):
        return (255, 255, 255, 255)
    if 5 <= x < 8 and y < 5:
        return (224, 32, 16, 255)
    if 12 <= x < 14 and y >= 5:
        return (16, 160, 64, 255)
    if (4 <= x < 7 or 14 <= x < 17) and 4 <= y < 6:
        return (255, 255, 255, 255)
    return (32, 64, 128, 255)


write_frame("bitmapdata_clone_transparency", cloned_bitmaps)


# EN: Preserve destination red and blue and copy only visible source red values into green.
# RU: Сохранить красный и синий каналы назначения и записать видимый красный канал в зелёный.
def clipped_channel(x, y):
    if not (7 <= x < 13 and 4 <= y < 8):
        return (255, 255, 255, 255)
    if x < 9 and y >= 5:
        return (64, 176 if x == 7 and y >= 6 else 48, 128, 255)
    return (64, 32, 128, 255)


write_frame("bitmapdata_copychannel_clip", clipped_channel)


# EN: Return the white composite of each original bitmap coordinate.
# RU: Вернуть исходный пиксель растра, скомпонованный с белым фоном.
def scroll_pattern(x, y):
    if (x, y) == (2, 1):
        return (255, 255, 255, 255)
    if (x, y) == (4, 3):
        return (32, 32, 192, 255)
    if 1 <= x < 4 and 1 <= y < 3:
        return (32, 128, 96, 255)
    return (192, 64, 32, 255)


# EN: Sample the original pattern at the translated position or preserve the exposed edge.
# RU: Взять исходный пиксель по смещённым координатам или сохранить открывшуюся кромку.
def scrolled_bitmaps(x, y):
    for left, delta in ((3, 1), (13, -1)):
        column, row = x - left, y - 5
        if 0 <= column < 5 and 0 <= row < 4:
            source_x, source_y = column - delta, row - delta
            if 0 <= source_x < 5 and 0 <= source_y < 4:
                return scroll_pattern(source_x, source_y)
            return scroll_pattern(column, row)
    return (255, 255, 255, 255)


write_frame("bitmapdata_scroll_overlap", scrolled_bitmaps)


# EN: Describe the two replaced regions and the remaining blue region after the two fills.
# RU: Задать две заменённые области и оставшуюся синюю область после двух заливок.
def flooded_regions(x, y):
    palette = {
        "g": (48, 144, 96, 255),
        "w": (64, 32, 16, 255),
        "b": (32, 64, 128, 255),
        ".": (255, 255, 255, 255),
    }
    rows = ("ggwbbbb", "ggwbbbb", "ww.wwww", "ww...ww", "www..ww")
    if 8 <= x < 15 and 6 <= y < 11:
        return palette[rows[y - 6][x - 8]]
    return palette["."]


write_frame("bitmapdata_flood_boundaries", flooded_regions)
PY
