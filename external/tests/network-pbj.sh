#!/usr/bin/env bash
# Copyright (c) 2026 bhgv
# EN: Check both native AS3 builds against the authored PBJ traces and require JIT execution.
# RU: Сверить две нативные сборки AS3 с исходными трассами PBJ и проверить исполнение JIT.
set -euo pipefail

compiler=${1:?native-as3-movie required}
runner=${2:?AVM2 timeline runner required}
shift 2
root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
exec python3 "$root/tools/native-as3/run_trace.py" --compiler "$compiler" --runner "$runner" \
    --swf-version 10 --require-jit "$@"
