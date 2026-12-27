# SWF 12 · Negotiate enhanced capture settings

[Русский](README.ru.md) · [API](../../../doc/AVM2_MICROPHONE_ENHANCED.md) · [Source](EnhancedMicrophoneMovie.as)

Use this movie when an application host may provide a processed microphone
source, but must also work without that capability. The constructor creates
an independent default options record, then selects the single source with
getEnhancedMicrophone. It checks ordinary capture independently, so lack of an
enhanced adapter is not treated as an error. When present it requests headset
mode, a 256 ms echo path and disabled nonlinear processing.

The movie changes the local record after assigning it, demonstrating that the
request was copied. The immediately read settings remain the old applied values.
The owner test takes the request, confirms it with the copied actual options,
runs GC and prepares rendering. Event.RENDER now reads the confirmed snapshot,
including the fixture's reported voice state. In a real host, confirm only the
settings accepted by its DSP, and supply processed PCM.

Build with CMake 3.10, FVM_BUILD_TESTS=ON and FVM_RUFFLE_ASC_ROOT pointing to the
pinned source compiler checkout; run from the build directory:

```sh
cmake --build . --target flashvm_tests_microphone_enhanced
cmake --build . --target flashvm_tests_avm2_microphone_enhanced
ctest -V -R '^flashvm_tests_(avm2_)?microphone_enhanced$'
```

The runner produces temporary SWFs for two ASC optimization settings, versions
9–12, six API selectors, both engines and three host states (no microphone,
ordinary microphone, enhanced adapter). Only FP10.3 admits the new typed
classes. The C fixture checks validation, pending and stale tickets, GC and
replacement. Successful enhanced capture ends with `after headset 256 false 1`.
No physical mic, acoustic cancellation or compiled asset is required or claimed.
The owner revokes the adapter and closes its real device during teardown.
