# Stage3D baseline and constrained profile (FP11.4)

[Русский](AVM2_CONTEXT3D_PROFILE.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [AGAL programs](AVM2_STAGE3D_PROGRAMS.md) · [R23](SWF13_3D_ROADMAP.md)

A profile describes the admitted operations of a device generation, not GPU
availability. Since 0.2770 the CPU reference supports a bounded constrained
profile alongside the existing baseline profile.

## AS3 API

```actionscript
// FP11.4, SWF17 or newer. Register context3DCreate and error first.
stage.stage3Ds[0].requestContext3D(
    Context3DRenderMode.AUTO, Context3DProfile.BASELINE_CONSTRAINED);
```

- `Context3DProfile.BASELINE:String = "baseline"` and
  `Context3DProfile.BASELINE_CONSTRAINED:String = "baselineConstrained"`:
  fixed read-only static constants in `flash.display3D`. The declaring
  SWF and host target must admit FP11.4. The same gate applies to name
  resolution, dynamic lookup and reads from a borrowed class object.
- `Stage3D.requestContext3D(mode:String = "auto",
  profile:String = "baseline"):void`: at FP11.4, coerce both supplied strings
  in argument order; auto/software select the CPU provider. Unknown mode or
  profile raises ArgumentError; a second argument is not admitted on an
  earlier calling domain. Existing zero/one-argument calls use baseline.
  No synchronous guest event or caller pointer is retained.
- Earlier domains cannot access the new class. See [Stage3D profile matching](AVM2_STAGE3D_PROFILE_MATCHING.md) for 0.2775; unknown and out-of-profile names are rejected.

## Owner boundary and lifetime

Each Stage3D plane retains a native FIFO of up to 1024 requests, including
the captured profile. The render boundary processes one request across
planes in round-robin order. Same-profile request keeps the live identity;
a different profile creates a new generation, publishes it and retires the
previous context and all its resources. Failure retains any existing
generation and dispatches an error event instead of context3DCreate.
Only one live constrained context is admitted per FlashVM Stage owner;
other planes may retain baseline devices. A constrained request on another
plane fails at its own completion boundary until the first is retired.
Explicit dispose cancels queued work and optionally recreates the same
profile; host device loss collapses pending requests to one recreation
of the lost profile. This is owner-local, not a process-wide hardware claim.

## Limits

| Scope | Enforcement |
| --- | --- |
| ALU | Each decoded AGAL1 stage has a 64-unit logical budget; matrix rows and comparisons consume multiple units. |
| Texture reads | At most four tex instructions in each stage, conservatively bounding the subset. The common decoder still validates operands, initialization, sampler state, linking and AGAL1 format. |
| Replacement | If either stage exceeds its limit, Program3D.upload rejects the whole pair before publishing; the previous program remains usable. |
| Placement | Constrained configureBackBuffer and subsequent x/y changes require its full extent inside logical Stage pixels. present rechecks after host resize; reconfigure or move back into bounds to recover. |
| Other resources | Existing device byte/geometry/texture/multisample limits are unchanged. |

Historical descriptions distinguish a hardware ALU budget, texture
instructions and texture indirections. This implementation deliberately
restricts raw tex operations and uses a logical cost model; it does not
claim exact shader-model-2 lowering or historical register-bank limits.
The CPU reference still composites its separate front plane; hardware
direct-backbuffer coupling, display-list updates driven exclusively by
present(), combined readback/alpha behavior, host-wide GPU exclusivity
and historical exception details remain open. No new GPU provider is added.

## Regression and references

[Mixed-domain guest test](../tests/avm2_stage3d_profile.cpp) executes genuine
SWF16/17 closures in both root orders (AUTO and host ceilings FP11.3/11.4),
checking class lookup, borrowed reads, reflection, arity, FIFO, generation
change, second constrained failure, placement, resize and loss/recreation.
[Native AGAL test](../tests/graphics_program_constrained.c) covers 64/65
ALU, comparison expansion, four/five reads and retained previous pair.

[Historical profile reference](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DProfile.html) ·
[FP12 getter version](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html#profile) ·
[FP11.4 release notes (historical mirror)](https://blog.zengrong.net/uploads/2012/07/air3-4_flashplayer11-4_p1_releasenotes.pdf).

[Profile constants and bounds](../src/avm2/stage3d_profiles.cpp) ·
[Request FIFO](../src/avm2/stage3d_requests.hpp) ·
[Context lifetime](../src/avm2/stage3d_objects.cpp) ·
[Native limits](../src/capi/agal_constrained.c) ·
[Transactional program upload](../src/capi/graphics_program.c).

[FP16 Standard Constrained](SWF27_SUBSET.md#limited) uses the same Standard host budget with an independent single-output profile. See the register and texture limits.
