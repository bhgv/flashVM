# R55 · Local bridge checks for G8

[Русский](G8_LOCAL_BRIDGE.ru.md) · [Roadmap](AIR_COMPATIBILITY_ROADMAP.md) · [Known limits](SWF_HOST_LIMITS.md) · [StyxRPC](../../lib/styxrpc/README.md)

Run this group on a development machine to exercise live FlashVM and DisVM processes. The tests compile the Limbo fixtures from source and pass a connected socket or open a loopback TCP listener. Build the [AS3 button lesson](../examples/embedding/lease_button/README.md) with its native movie compiler and shared library. Use a matching [DisVM build](../../disVM/README.md) with the terminal SDK, and a local install of [Styx](../../lib/styx/README.md) and [Unibus](../../lib/libunibus/README.md) under build/sdk. Start from the repository root and adjust the build paths. Omit STYXRPC_DISVM_LIMBO to use bootstrap/limbo-bootstrap inside the DisVM build directory.

~~~sh
root=$(pwd)
mkdir -p build/styx-bridge
(
  cd build/styx-bridge &&
  cmake -DCMAKE_PREFIX_PATH="$root/build/sdk" \
    -DBUILD_TESTING=ON -DSTYXRPC_EXAMPLES=ON -DSTYXRPC_HOSTED=ON \
    -DSTYXRPC_DISVM_SOURCE="$root/disVM" \
    -DSTYXRPC_DISVM_BUILD="$root/build/disvm" \
    -DSTYXRPC_DISVM_LIMBO="$root/build/disvm/own-limbo/limbo_dis" \
    -DSTYXRPC_FLASHVM_TEST_HOST="$root/build/lesson/flashvm_tests_styxrpc_host" \
    "$root/lib/styxrpc" &&
  cmake --build . --target styxrpc-device &&
  ctest -N -L flashvm-g8-local &&
  ctest --output-on-failure -L flashvm-g8-local
)
~~~

Check the list before accepting a run. A CTest configuration with no matching tests must not be counted as a pass.

| Group | Cases | What to check |
| --- | ---: | --- |
| FlashVM to DisVM | 40 | Ten profiles, including direct calls, retained channels, PID graphs and module loading |
| DisVM to FlashVM | 44 | Eleven profiles, including reverse calls, SWF control and nested VFS playback |
| Process launch | 4 | Two transports with both DisVM execution modes |
| VFS device | 2 | One local socket pair and one TCP connection |

The 84 directional cases cross two transports with both DisVM modes. The module lesson also checks actual FlashVM interpreter and JIT entries, including SWF 9 and AIR SWF 51 [lease calls](../tests/styxrpc/module-lease.cpp). The [broker test](../tests/styxrpc/module-remote.inc) starts with three targets. Single revocation and two unloads leave two, one and zero. The test [driver](../../lib/styxrpc/tests/flashvm/run.py) checks process results and peer markers. Declarations live in [DisvmTests.cmake](../../lib/styxrpc/cmake/DisvmTests.cmake).

## Diagnostics

Use `ctest -V -R '^styxrpc-channel-flash-to-dis-'` to see queue cancellation results. A cancellation before the guard is submitted is distinct from one with an uncertain effect. Do not retry an uncertain operation. The [channel fixture](../tests/styxrpc/channel.c) explicitly requires an immediate stop, then checks the pending operation. Only confirmed pre-submit stops may start a fresh test with a longer setup window (100, 300, 900 ms). All three early stops fail the test. The original lease must still receive the expected value. Record timing failures separately from the successful run.

The [FRE object](FVM_FRE_CONTEXT_OBJECT.md) and [ANE registration](FVM_FRE_EXTENSION_OPEN_ANE.md) have separate runtime tests. This group cannot certify a second machine, a trusted remote session, physical devices or the rest of G8.
