#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Rebuild SWF 9 from pinned external sources and keep the independent oracles.
# RU: Собрать SWF 9 из закреплённых внешних исходников с независимыми эталонами.
set -eu

if [ "$#" -ne 2 ]; then
    echo "Usage: build-source-reference.sh PINNED_AVM2_DIRECTORY OUTPUT_DIRECTORY" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
PLAYERGLOBAL_HOME=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME
fixtures=$(cd "$1" && pwd)
mkdir -p "$2"
output=$(cd "$2" && pwd)
printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/reference-flex.xml"


# EN: Compile an external fixture with its original stage dimensions. A library
# test can use an output-local document wrapper. A fifth argument selects the
# separate source directory when it differs from name's fixture directory.
# RU: Собрать внешний тест с исходными размерами сцены. Для теста-библиотеки
# локальный класс документа вызывает его конструктор. Пятый аргумент задаёт
# исходный каталог, если он отличается от каталога теста name.
compile_reference() {
    name=$1
    entry=$2
    width=$3
    height=$4
    "$sdk/bin/mxmlc" -load-config="$output/reference-flex.xml" \
        -compiler.external-library-path="$PLAYERGLOBAL_HOME/9.0/playerglobal.swc" \
        -compiler.source-path="${5:-"$fixtures/$name"}" -compiler.optimize=true \
        -target-player=9.0.0 -swf-version=9 -compiler.debug=false -compiler.compress=false \
        -compiler.omit-trace-statements=false -static-link-runtime-shared-libraries=true \
        -default-size "$width" "$height" -default-background-color 0xFFFFFF \
        -output="$output/$name/Test-v9.swf" "$entry"
}


# EN: Create the Flex document entry in name's output directory. arguments is
# 'this' when the upstream test receives its MovieClip, or empty otherwise.
# RU: Создать класс документа Flex в каталоге результата name. arguments
# равен 'this', если внешний тест принимает MovieClip, иначе пуст.
write_wrapper() {
    name=$1
    arguments=$2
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
            new Test($arguments);
        }
    }
}
EOF
}

for fixture in focus_remove_document bitmapdata_draw_colortransform edittext_paragraph_methods; do
    mkdir -p "$output/$fixture"
done

# EN: Exercise the same attachment transitions through the document container.
# The two substitutions affect placement only. The original trace is unchanged.
# RU: Выполнить те же переходы через контейнер документа. Две замены касаются
# только размещения. Исходная трасса сохраняется.
python3 - "$fixtures/focus_remove/Test.as" "$output/focus_remove_document/Test.as" <<'PY'
from pathlib import Path
import sys

test = Path(sys.argv[1]).read_bytes()
for invocation in (b"addChild(obj)", b"removeChild(obj)"):
    stage_call = b"stage." + invocation
    if test.count(stage_call) != 1:
        raise SystemExit("Unexpected focus_remove source")
    test = test.replace(stage_call, b"this." + invocation, 1)
Path(sys.argv[2]).write_bytes(test)
PY
compile_reference focus_remove_document "$output/focus_remove_document/Test.as" 50 50 "$fixtures/focus_remove"
cp "$fixtures/focus_remove/output.txt" "$output/focus_remove_document/output.txt"
compile_reference edittext_paragraph_methods "$fixtures/edittext_paragraph_methods/Test.as" 550 400
cp "$fixtures/edittext_paragraph_methods/output.txt" "$output/edittext_paragraph_methods/output.txt"
compile_reference bitmapdata_draw_colortransform "$fixtures/bitmapdata_draw_colortransform/test.as" 500 375
cp "$fixtures/bitmapdata_draw_colortransform/output.expected.png" "$output/bitmapdata_draw_colortransform/"
write_wrapper bitmapdata_draw_alpha_erase this
compile_reference bitmapdata_draw_alpha_erase "$output/bitmapdata_draw_alpha_erase/ReferenceRoot.as" 550 400
cp "$fixtures/bitmapdata_draw_alpha_erase/output.expected.png" "$output/bitmapdata_draw_alpha_erase/"
cp "$fixtures/bitmapdata_draw_alpha_erase/output.txt" "$output/bitmapdata_draw_alpha_erase/"
write_wrapper try_catch_typed ''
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
