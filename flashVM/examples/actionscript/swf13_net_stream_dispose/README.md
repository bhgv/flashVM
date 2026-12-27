# Release and reuse a NetStream (SWF13)

[Русский](README.ru.md) · [API](../../../doc/AVM2_NET_STREAM_DISPOSE.md)

The [document](NetStreamDisposeMovie.as) makes two Video surfaces share one
local connection and one NetStream. The supplied host fixture publishes a
synthetic pixel at each `paint` trace, without downloading media.

1. Open a local NetConnection and attach both Video objects.
2. Start the progressive request; the test host accepts it and presents a pixel.
3. Call close and observe that the ordinary surfaces still own the last picture.
4. Invoke dispose through a bound Function. An extra argument must fail; the
   correct call clears both surfaces while preserving their attachments.
5. Play again, dispose twice, and play a third time. Outside the document
   the fixture exercises the public C ABI and StageVideo, with a GC cycle.

The [expected trace](NetStreamDisposeMovie.trace.txt) describes the visible
FP11.0 case. Older profiles print only `hidden`. Compile the document with
the independent ASC runner; do not check generated SWF or ABC into Git.

From the repository root (CMake 3.10 compatible):

```sh
mkdir -p build-net-dispose
cd build-net-dispose
cmake ../flashVM -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_TESTS=ON \
  -DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle
cmake --build . --target flashvm_tests_avm2_net_stream_dispose
ctest -V -R '^flashvm_tests_avm2_net_stream_dispose$'
```

The test drives the normal interpreter and actual native JIT in SWF12/13
under seven profile choices. It requires the ASC toolchain; a skipped test
does not count as a pass. No graphical display or decoder is required.
