#!/bin/sh
# Copyright (c) 2026 bhgv
# EN: Build independent ABC plans and the movie that transfers their worker graph.
# RU: Собрать отдельные планы ABC и фильм, передающий их граф рабочему потоку.
set -eu
if [ "$#" -ne 1 ]; then
    echo "Usage: build-worker-domains.sh OUTPUT_DIR" >&2
    exit 2
fi
: "${FLEX_HOME:?Set FLEX_HOME to the Apache Flex SDK directory}"
sdk=$(cd "$FLEX_HOME" && pwd)
playerglobal=$(cd "${PLAYERGLOBAL_HOME:-"$sdk/frameworks/libs/player"}" && pwd)
export PLAYERGLOBAL_HOME="$playerglobal"
mkdir -p "$1"
output=$(cd "$1" && pwd)
mkdir -p "$output/demo"
cd "$(dirname "$0")"
printf '<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n' > "$output/worker-flex.xml"

"$sdk/bin/compc" -load-config="$output/worker-flex.xml" \
    -compiler.external-library-path="$playerglobal/9.0/playerglobal.swc" \
    -compiler.source-path=. -include-classes demo.CrossWorkerBase \
    -target-player=9.0.0 -swf-version=9 -output="$output/worker-base.swc"
"$sdk/bin/compc" -load-config="$output/worker-flex.xml" \
    -compiler.external-library-path="$playerglobal/9.0/playerglobal.swc" \
    -compiler.source-path=worker-api -include-classes flashvm.Async flashvm.Task flashvm.TaskResult flashvm.Channel \
    -target-player=9.0.0 -swf-version=9 -output="$output/worker-api.swc"
"$sdk/bin/compc" -load-config="$output/worker-flex.xml" \
    -compiler.external-library-path="$playerglobal/9.0/playerglobal.swc" \
    -compiler.source-path=../../../../lib/styxrpc/tests/flashvm/fixtures/avm2/stubs -include-classes flashvm.Ref \
    -target-player=9.0.0 -swf-version=9 -output="$output/worker-ref.swc"

# EN: Compile a single independent SWF with the selected optimization and any external libraries.
# RU: Собрать один независимый SWF с выбранной оптимизацией и внешними библиотеками.
compile_worker_movie() {
    optimize=$1 target=$2 document=$3
    shift 3
    "$sdk/bin/mxmlc" -load-config="$output/worker-flex.xml" \
        -compiler.external-library-path="$playerglobal/9.0/playerglobal.swc" \
        -compiler.source-path=. -compiler.optimize="$optimize" -compiler.debug=true \
        -compiler.omit-trace-statements=false -target-player=9.0.0 -swf-version=9 \
        -output="$output/$target-$optimize.swf" "$@" "demo/$document.as"
}

for optimize in true false; do
    compile_worker_movie "$optimize" WorkerDomainBase WorkerDomainBaseMovie
    compile_worker_movie "$optimize" WorkerDomainDerived WorkerDomainDerivedMovie \
        -compiler.external-library-path+="$output/worker-base.swc"
    compile_worker_movie "$optimize" WorkerDomains WorkerDomainsMovie \
        -compiler.external-library-path+="$output/worker-api.swc" \
        -compiler.external-library-path+="$output/worker-ref.swc"
    compile_worker_movie "$optimize" LexicalRef LexicalRefMovie \
        -compiler.external-library-path+="$output/worker-ref.swc"
    python3 - "$output" "$optimize" <<'PY'
from pathlib import Path
import sys

output = Path(sys.argv[1])
child = (output / f"WorkerDomainDerived-{sys.argv[2]}.swf").read_bytes().hex()
(output / "demo" / "WorkerReturnBytes.as").write_text(
    "package demo { public class WorkerReturnBytes {\n"
    f'public static const image:String = "{child}";\n'
    "} }\n", encoding="utf-8"
)
PY
    compile_worker_movie "$optimize" WorkerReturnedPlans WorkerReturnedPlansMovie \
        -compiler.external-library-path+="$output/worker-api.swc" \
        -compiler.external-library-path+="$output/worker-ref.swc" -compiler.source-path+="$output"
    compile_worker_movie "$optimize" WorkerLifetimeBranch WorkerLifetimeBranch
    compile_worker_movie "$optimize" WorkerLifetimeLeaf WorkerLifetimeLeaf \
        -compiler.external-library-path+="$output/worker-api.swc" \
        -compiler.external-library-path+="$output/worker-ref.swc"
    compile_worker_movie "$optimize" WorkerLifetime WorkerLifetimeMovie \
        -compiler.external-library-path+="$output/worker-api.swc" \
        -compiler.external-library-path+="$output/worker-ref.swc"
done
