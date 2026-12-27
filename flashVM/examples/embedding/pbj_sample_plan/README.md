# Sample a PBJ texture through shared C APIs

[Русский](README.ru.md) · [Sampled plan](../../../doc/PBJ_SAMPLE_PLAN.md)

1. Read [pbj_texture.h](../../../include/flashvm/pbj_texture.h) and [pbj_sample_plan.h](../../../include/flashvm/pbj_sample_plan.h).
2. Build embedding target `flashvm_examples_embedding_pbj_sample_plan_main` and run it.
3. [main.c](main.c) emits PBJ version, register declarations, texture declaration (index 7) and a nearest sample opcode from source. It creates the sampled plan, then frees the source directory.
4. The callback binds wire index 7 to a counted 2 × 2 two-channel float view, using the common sampler. The grid passes pixel centers to the coordinate lanes.
5. The output is four rows of pairs: `0.0 10.0`, `2.0 12.0`, `4.0 14.0`, `6.0 16.0`.

Change the sample opcode and grid origin to explore interpolation. Error returns stop the grid before the failing sample. The public texture-free constructor and runner retain their original contract. No VM, GPU, compiled test movie or PBJ binary is required in Git.

The additional [C regression](../../../tests/pbj_sample_plan.c) generates RGBA samples for 1–4 declared channels and checks zero padding, two-row output and exact counts. Pass four optional paths to the historical float1/2/3/4 PBJ files from the pinned pixelbender_shaderjob_output_channels suite (or the legacy three paths for float2/3/4). The test also checks failure on a read of erroneous padding, a real zero divisor, a callback failure and successful overwrite before output. See the [proof rule](../../../doc/PBJ_SAMPLE_PLAN.md). External binaries stay outside Git.
