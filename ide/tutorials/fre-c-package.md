# 2. Read an ANE descriptor

[Русский](fre-c-package.ru.md) · [Course](fre-c-start.md) · [API](fre-c-api-context.md)

![The descriptor and two files under the selected platform in META-INF/ANE](images/fre-c-package.svg)

Before porting an AIR extension, identify its extension ID, platform and entry point. The filename alone cannot tell you which code a particular application expects. This optional exercise is separate from the C program we start in lesson 3.

## Follow the archive paths

In the ZIP32 archive, read `META-INF/ANE/extension.xml` with [fvm_ane_read_descriptor](../../flashVM/doc/FVM_ANE_READ_DESCRIPTOR.md). Supply a separate output buffer of up to 256 KiB for the decoded descriptor. Pass the returned byte count to the next step. The reader adds no zero byte.

```xml
<extension xmlns="http://ns.adobe.com/air/extension/51.0">
  <id>org.flashvm.meter</id>
  <versionNumber>1.0</versionNumber>
  <platforms>
    <platform name="Linux-x86-64">
      <applicationDeployment>
        <nativeLibrary>meter.so</nativeLibrary>
        <initializer>init_meter</initializer>
      </applicationDeployment>
    </platform>
  </platforms>
</extension>
```

For this example the two members are `META-INF/ANE/Linux-x86-64/library.swf` and `META-INF/ANE/Linux-x86-64/meter.so`. The initializer spelling `init_meter` names an export in the hypothetical library. The following lessons pass a local initializer directly, so no external library is needed.

## Select a platform

This helper takes XML bytes, their exact size and a writable result. When testing with a C string literal, pass `sizeof(xml_array) - 1`. The output structure stores slices into that array. Keep it alive and unchanged while reading the result.

```c
#include "flashvm/ane.h"

FVM_Result inspect(const char *xml, size_t length, FVM_ANEInfo *out)
{
    static const char platform[] = "Linux-x86-64";
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->struct_size = sizeof(*out);
    return fvm_ane_select_platform(xml, length,
        platform, sizeof(platform) - 1, out);
}
```

Check `FVM_OK` before using `out->native_library`. Its size is eight bytes. Use the size when printing or comparing because a slice has no terminator. Try `linux-x86-64` instead. [fvm_ane_select_platform](../../flashVM/doc/FVM_ANE_SELECT_PLATFORM.md) returns `FVM_NOT_FOUND` for a missing platform. Case matters and even `default` requires an explicit request.

To check the payload, pass an independently expected extension ID and platform to [fvm_ane_read_library](../../flashVM/doc/FVM_ANE_READ_LIBRARY.md). Choose `FVM_ANE_ACTIONSCRIPT` or `FVM_ANE_NATIVE` per call. A decoded member can occupy up to 64 MiB. CRC and format checks establish neither authorship nor permission to execute code.

## Check the parser

From the build directory in lesson 1, run the [metadata cases](../../flashVM/tests/ane_metadata.c). They test exact selection, malformed XML and missing fields. A zero exit status means the checks passed.

```sh
cmake --build . --target flashvm_tests_ane_metadata
./flashvm_tests_ane_metadata
```

[Previous](fre-c-start.md) · [Next](fre-c-counter.md)
