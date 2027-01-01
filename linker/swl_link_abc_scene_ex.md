# Exact SWLP1 and SWC project output target

In SWL 0.3.57 all three functions also accept [explicit AIR encodings](swl_link_abc_movie_ex.md) for SWF 44, 50 and 51. [SWC dictionary relocation](src/swc_dictionary.inc) precedes compression.

[Русский](swl_link_abc_scene_ex.ru.md) · [SWL overview](README.md) · [SWL header](include/swl.h) · [SWC header](include/swl_swc.h) · [Scene implementation](src/scene.c) · [SWC implementation](src/swc_link.c)

SWL 0.3.35 adds project-level versions of the [one-frame packager](swl_link_abc_movie_ex.md).
The original functions and structs retain their ABI and behavior:
SWLP1 automatically picks SWF9, or SWF10 for winding records, FWS/CWS.

| Input | Exact target function |
| --- | --- |
| Borrowed plan and ABC blocks | `swl_link_abc_scene_ex` |
| Whole project and SWC libraries | `swl_link_swc_project_ex` |
| Project with reachable ABC selection | `swl_link_swc_reachable_ex` |

```c
int result = swl_link_abc_scene_ex(plan, size, blocks, count, document_class,
    13, SWL_ABC_ZWS, writer, user, error, capacity);
```

The `plan/size`, `blocks/count`, `document_class`, `writer/user`,
`error/capacity` arguments follow the [original contract](swl_link_abc_scene.md).
SWC uses `options` and the existing `SwlAbcProject` instead of the
plan and blocks, as in [SWC linking](swl_link_swc_project.md).
The added arguments are version 9–43 and encoding `SWL_ABC_FWS`,
`SWL_ABC_CWS` or `SWL_ABC_ZWS` (SWF13–43 with the encoder only).
Version zero is invalid. If a W record requires SWF10, SWF9 fails
before writer rather than being silently promoted. On success writer
receives exactly one complete movie; on invalid input/encoding failure
it receives none. Return 1/0 means success/failure. New calls open
no files and preserve borrowing and symbol relocation/selection.
They do not enforce the versioned AS3 class and member catalogue;
input SWCs remain the established Player 9 reader profile.

## Example

Compile ABC from [ZwsMovie.as](../flashVM/examples/actionscript/swf13_zws/ZwsMovie.as).
The [ZwsMovie.swlp](../flashVM/examples/actionscript/swf13_zws/ZwsMovie.swlp)
plan has two named scenes, a W contour and a placement on the second frame:

```sh
swl abc scene.swf ZwsMovie.abc --scene ZwsMovie.swlp --document-class ZwsMovie --swf-version 13 --zws
```

Omit `--zws` for CWS or replace it with `--uncompressed` for FWS.
Keep generated files in build/ or temporary directories, not Git.
Tests compare FWS/CWS bodies, independently decode ZWS, check SWF9
rejection for W and no writer calls, ABC selection and SWC ID relocation.
