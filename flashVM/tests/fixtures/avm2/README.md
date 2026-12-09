# SWF 9 document class and domain fixtures

[Русский](README.ru.md) · [ABC playback profile](../../../doc/SWF_DOCUMENT_METADATA.md#abc-container)

Apache Flex 4.16.1 built these original SWF 9 files. [Main.as](demo/Main.as)
prints from the static initializer, then writes the native root's `x` and
reads the first frame and its coordinate from the constructor. [Fails.as](demo/Fails.as)
starts a `Sprite` document and terminates with an uncaught exception.
[The playback test](../../avm2_document_class.cpp) checks initialization order,
root identity, one attempt per load, frame loops, reload and failed resolution.
It selects the interpreter and JIT, and checks their actual entry counts.

[DomainMain.as](demo/DomainMain.as) reads and increments the package variable
in [counter.as](demo/counter.as). With default optimization Flex emits both
scripts in one lazy `DoABC`. The other build emits two `DoABC` tags. Both
movies print `domain value 18`. The [domain test](../../avm2_movie_domains.cpp)
loads both original files as roots and as nested movies with independent
state. The [Styx VFS test](../../styxrpc/avm2-movies.c) runs AVM1 load requests
for those bytes in a memory filesystem and checks error recovery and unload.

Use the Apache Flex SDK with the Flash Player 9 `playerglobal.swc` available at
`$PLAYERGLOBAL_HOME/9.0/playerglobal.swc`. Run from this directory. The explicit
trace option keeps the observables in the output, and `-compiler.compress=false`
makes Main an FWS file. Fails uses the compiler's ordinary CWS output.

```sh
export PLAYERGLOBAL_HOME="/path/to/sdk/frameworks/libs/player"
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=Main.swf demo/Main.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false \
  -static-link-runtime-shared-libraries=true -output=Fails.swf demo/Fails.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=DomainMain.swf demo/DomainMain.as
/path/to/sdk/bin/mxmlc -compiler.source-path=. -compiler.optimize=false -target-player=9.0.0 -swf-version=9 \
  -compiler.debug=false -compiler.omit-trace-statements=false -compiler.compress=false \
  -static-link-runtime-shared-libraries=true -output=DomainSeparate.swf demo/DomainMain.as
```

Compiler date fields can differ on regeneration. The test uses both actual
files and derives two FWS failure and timeline cases from Main in memory.
Build `flashvm_tests_avm2_document_class` with `FVM_BUILD_TESTS=ON`, then
run `ctest -R avm2_document_class --output-on-failure` in the build directory.
The successful document emits `class initialized` then `document ready 1 7`.
The other emits `constructor started` and throws `constructor failed`.
Build `flashvm_tests_avm2_movie_domains` and run
`ctest -R avm2_movie_domains --output-on-failure` to check domain resolution. On a Unix host with the Styx
SDK enabled, build `flashvm_tests_styxrpc_avm2_movies` and run
`ctest -R styxrpc_avm2_movies --output-on-failure` for VFS playback.
