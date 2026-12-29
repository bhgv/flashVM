# Stage3D profile identification and matching (R24)

[Русский](AVM2_STAGE3D_PROFILE_MATCHING.ru.md) · [Stage3D](AVM2_STAGE3D.md) ·
[Baseline and constrained](AVM2_CONTEXT3D_PROFILE.md) · [SWF21–24](SWF24_SUBSET.md)

FlashVM 0.2775 separates the profile actually created by the graphics
provider from the names admitted by the guest API. API admission is not a
claim that the underlying device can provide the profile.

## AS3 API

| Member | Version | Contract in this implementation |
| --- | --- | --- |
| `Context3DProfile.BASELINE_EXTENDED:String` | FP11.8 / SWF21 | Read-only static constant `"baselineExtended"`. A single-profile request recognizes it; by default the provider reports asynchronous unavailability; [explicit CPU opt-in](AVM2_STAGE3D_EXTENDED.md) is available. |
| `Context3DProfile.STANDARD:String` | FP14 / SWF25 | Asynchronous refusal by default. Enable direct CPU requests with [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md). |
| `Context3DProfile.STANDARD_CONSTRAINED:String` | FP16 / SWF27 | [`standardConstrained`](SWF27_SUBSET.md#limited) |
| `Context3DProfile.STANDARD_EXTENDED:String` | FP17 / SWF28 | [`standardExtended`](SWF28_SUBSET.md#targets) — asynchronous refusal. |
| `Context3D.profile:String` | FP12 / SWF23 | Actual generation profile — `baseline`, `baselineConstrained`, `baselineExtended`, `standard`, `standardConstrained`. |
| `Stage3D.requestContext3DMatchingProfiles(profiles:Vector.<String>):void` | FP12 / SWF23 | Admit a nonempty exact typed vector of known profiles; schedule hardware negotiation without software fallback. |

The gate uses the executing movie's SWF ceiling and configured API cap,
including lookup, reflection, borrowed receivers and dispatch. Older callers
cannot read or call these members even on a handle created by a newer movie.
Missing native members may still return a VM missing/unsupported status
rather than the exact historical guest exception.

```actionscript
import flash.display.Stage3D;
import flash.display3D.Context3DProfile;
import flash.events.Event;
import flash.events.ErrorEvent;

var plane:Stage3D = stage.stage3Ds[0];
plane.addEventListener(Event.CONTEXT3D_CREATE, function(e:Event):void {
    trace(plane.context3D.profile);
});
plane.addEventListener(ErrorEvent.ERROR, function(e:ErrorEvent):void {
    trace(e.text);
});
plane.requestContext3DMatchingProfiles(
    new <String>[Context3DProfile.BASELINE_EXTENDED,
                 Context3DProfile.BASELINE]);
```

The example requires FP12 or newer. On the current CPU reference it reports
an error at the next serviced render boundary, not a creation event. For
software baseline explicitly use the existing single-profile request instead.

## Validation, ownership and asynchronous completion

- The matching method requires one argument (1063 on wrong arity).
  Non-Vector.<String> input fails coercion (1034); empty lists, null/unknown
  entries and names outside the admitted profile set fail with ArgumentError
  (2008). Each element consumes the shared execution work budget.
- A context3DCreate listener must already be registered. A matching request
  cannot overlap any queued request on that plane, in either direction.
  Rejection leaves the queue and live generation unchanged. Existing ordinary
  requests retain the 1024-entry per-plane FIFO and round-robin processing.
- Admission copies no managed vector or string into the queue; the only
  captured data is a request kind. Mutation or collection of the vector
  cannot change the pending completion. This is sufficient for the
  unavailable-provider path; a future GPU implementation must capture the
  actual ordered list and negotiate according to the hardware contract.
- Matching requires hardware. The current provider cannot satisfy it, even
  if CPU baseline is live. It consumes the pending request, dispatches
  ErrorEvent.error at the render boundary and keeps any live context.
  A recognized single-profile baselineExtended request fails asynchronously by default.
  [Explicit host opt-in](AVM2_STAGE3D_EXTENDED.md) enables the CPU reference subset, not GPU matching.
- The concrete profile is recorded when a baseline/constrained generation is
  created. Context loss recreates the same concrete profile; historical
  handles retain their recorded name even after disposal (FlashVM diagnostic
  choice, not a claim about historical Player behavior).

These operations run on the plane's VM owner thread; event callbacks use the
existing delivery path. The current queue contains no GC references.

## Verification and remaining work

[Guest regression](../tests/avm2_stage3d_profile_matching.cpp) builds actual
SWF21–24 ABC closures alongside SWF20, with six API ceilings, both root orders
and interpreter/native JIT (96 combinations). It checks reflection, immutable
profile, argument errors, missing listener, queue exclusion, mutation/GC,
asynchronous errors, preservation of a live generation and loss/recreation.

Successful hardware negotiation, hardware baselineExtended, extended compressed textures, additional rectangle formats (BGRA/NPOT now covered by [RectangleTexture](AVM2_RECTANGLE_TEXTURE.md)), hardware-specific limits and historical
exception/acceptance comparisons remain open. No R24 completion is claimed.

[Profile decoder](../src/avm2/stage3d_profiles.cpp#L38) ·
[Member access](../src/avm2/stage3d_members.cpp#L113) ·
[Validation](../src/avm2/stage3d_calls.cpp#L94) ·
[Queue](../src/avm2/stage3d_requests.cpp#L21) ·
[Delivery](../src/avm2/stage3d_objects.cpp#L297).

Historical references:
[Stage3D matching](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/Stage3D.html#requestContext3DMatchingProfiles()) ·
[Context3D.profile](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html#profile) ·
[Context3DProfile](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DProfile.html).

## Standard (0.2828)

[Standard / AGAL2](GRAPHICS_AGAL2.md#guest-standard-02828) · [fvm_stage3d_configure_standard_reference](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.md)

## Standard (0.2797)

SWF25 with FP14 exposes the read-only `STANDARD` constant with value
`standard` through access and reflection. A class borrowed from a newer
movie cannot raise an older caller's cap. Explicit auto/software requests
and matching vectors recognize the exact name; unknown future or
differently cased names stay invalid. Without a complete Standard provider,
auto/software requests dispatch ErrorEvent asynchronously and keep any
live generation, including an opted-in baselineExtended context. Matching
still requires hardware: no false CPU fallback. Standard actually requires
MRT, float textures and AGAL2 (see [native subset](GRAPHICS_AGAL2.md)).
Historical parity and successful ordered hardware negotiation remain open.

The SWF21–25 regression now covers seven ceilings, both root orders and
both engines (140 cases); STANDARD lookup, auto/software requests and
matching refusal preserve a live generation even through GC. Rectangle,
GameInput, BufferUsage, ATF v2, wrap, sampler state and catalogue
regressions were also repeated.

0.2831 · [Context3D.setRenderToTexture · MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md#mrt)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:90](../include/flashvm/stage3d.h#L90) |
<!-- source-links:end -->
