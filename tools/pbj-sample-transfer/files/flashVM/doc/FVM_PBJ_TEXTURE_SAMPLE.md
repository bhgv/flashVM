# fvm_pbj_texture_sample

[Русский](FVM_PBJ_TEXTURE_SAMPLE.ru.md) · [Guide](PBJ_TEXTURE.md) · [Tutorial](../examples/embedding/pbj_sample_plan/README.md)

Header: [flashvm/pbj_texture.h](../include/flashvm/pbj_texture.h).

Sample a counted view at x, y. Specify nearest or linear, clamp or zero boundary and exact result count. Invalid shape or coordinate yields FVM_INVALID_ARGUMENT; an accessed nonfinite cell yields FVM_ERROR. Result unchanged on failure.

[Source](../src/capi/pbj_texture.c).
