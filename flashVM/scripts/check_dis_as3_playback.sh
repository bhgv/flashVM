#!/usr/bin/env bash
# Copyright (c) 2026 bhgv
# EN: Build matching compiler services and play the generated projects in FlashVM.
# RU: Собрать согласованные сервисы компиляции и проиграть проекты в FlashVM.
set -euo pipefail

if [[ $# != 1 || -z "$1" ]]; then
    echo "Usage / Запуск: bash flashVM/scripts/check_dis_as3_playback.sh BUILD_DIR" >&2
    exit 2
fi
root=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$1"
out=$(cd "$1" && pwd)
jobs=${FVM_BUILD_JOBS:-4} # Parallel build processes / Число одновременных процессов сборки.
export PYTHONDONTWRITEBYTECODE=1
options=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF)

# EN: Build selected targets in a component's own directory, propagating errors.
# RU: Собрать указанные цели в отдельном каталоге компонента с возвратом ошибок.
build_component() {
    local component=$1
    shift
    cmake --build "$out/$component" --parallel "$jobs" --target "$@"
}

# EN: Use only this checkout's generator, grammar frames and compiler libraries.
# RU: Использовать генератор, шаблоны грамматики и библиотеки из этого дерева.
cmake -S "$root/tools/coco-r-C" -B "$out/coco" "${options[@]}"
build_component coco cocor
generator=(-DCOCOR_ROOT="$root/tools/coco-r-C/upstream" -DCOCOR_EXECUTABLE="$out/coco/cocor")
cmake -S "$root/fir/v1" -B "$out/fir" "${options[@]}" "${generator[@]}" \
    -DFIR_TABLE_CORE_ROOT="$root/common/table"
build_component fir fir1_source fir1 fir1_opt
cmake -S "$root/linker" -B "$out/linker" "${options[@]}" \
    -DSWL_ZLIB_ROOT="$root/flashVM/external/zlib"
build_component linker swl
cmake -S "$root/compiler/as2" -B "$out/as2" "${options[@]}" "${generator[@]}"
build_component as2 as2_viewc

# EN: Keep the compiler in DisVM. Its output crosses the VM boundary as files.
# RU: Компилятор работает в DisVM. Результат передаётся между VM в файлах.
cmake -S "$root/disVM/runtime" -B "$out/dis" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DDVM_RUNTIME_COMPILER=ON -DDVM_RUNTIME_TESTS=ON \
    -DDVM_COMPILER_FIR_INCLUDE="$root/fir/v1/include" -DDVM_COMPILER_FIR_LIB="$out/fir" \
    -DDVM_COMPILER_SWL_INCLUDE="$root/linker/include" -DDVM_COMPILER_SWL_LIB="$out/linker" \
    -DDVM_FIR_SOURCE_COMPILER="$out/fir/fir1_source" -DDVM_FIR_COMPILER="$out/fir/fir1" \
    -DDVM_COMPILER_AS2_VIEW_INCLUDE="$root/compiler/as2/view" \
    -DDVM_COMPILER_AS2_VIEW_LIBRARY="$out/as2/view/libas2_view.a" \
    -DDVM_COMPILER_AS2_FRONTEND_LIBRARY="$out/as2/frontend/libas2_frontend.a"
build_component dis disvm

# EN: Run both Dis modes. FlashVM opens each movie in its own two modes.
# RU: Запустить оба режима Dis. FlashVM открывает каждый фильм в двух режимах.
cmake -S "$root/flashVM" -B "$out/player" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DFVM_DEFS_FILE="$root/flashVM/cmake/profiles/text-jit.defs" \
    -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
    -DFVM_DISVM_AS3_RUNTIME="$out/dis/disvm"
build_component player flashvm_avm2_native_project_checks
ctest --test-dir "$out/player" --no-tests=error -V -R '^flashvm_avm2_native_project_'
