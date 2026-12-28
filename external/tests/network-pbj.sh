#!/usr/bin/env bash
# Copyright (c) 2026 bhgv
# EN: Check both native AS3 builds against the authored PBJ traces and require JIT execution.
# RU: Сверить две нативные сборки AS3 с исходными трассами PBJ и проверить исполнение JIT.
set -euo pipefail

compiler=${1:?native-as3-movie required}
runner=${2:?AVM2 timeline runner required}
shift 2
test "$#" -gt 0
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT

for source in "$@"; do
    for mode in optimized unoptimized; do
        options=(--swf-version 10)
        if [ "$mode" = unoptimized ]; then
            options+=(--no-optimize)
        fi
        printf '%s SWF 10 %s\n' "${source##*/}" "$mode"
        "$compiler" "${options[@]}" "$scratch/case.swf" "$source"
        "$runner" --reference "$scratch/case.swf" "${source%.as}.trace.txt" 1 | tee "$scratch/trace.log"
        grep -Eq '^AVM2 timeline mode 1 on .* 0 native entries$' "$scratch/trace.log"
        grep -Eq '^AVM2 timeline mode 2 on .* [1-9][0-9]* native entries$' "$scratch/trace.log"
    done
done
