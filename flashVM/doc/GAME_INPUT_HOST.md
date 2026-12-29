# Host GameInput interface

[Русская версия](GAME_INPUT_HOST.ru.md)

FlashVM v0.2782 provides a common controller data ingress for R24. A platform
adapter selects devices and permissions, registers copied descriptors, and
publishes coherent samples. The native registry belongs to a context, not a
Stage or individual SWF. Enumeration indices may move; connection tokens
are not recycled. A retired token cannot affect a newly connected device.
Support defaults to false even if physical hardware is present.

This is the host foundation for GameInput (FP11.8/SWF21), not the
ActionScript API or a specific OS driver. Guest polling and the lifecycle
bridge are described below; sample caching is available in the guest; the [SDL2 adapter](GAME_INPUT_SDL.md) is available in 0.2790.
All operations run on the owner thread, without GC edges or callbacks.
One lazily allocated bounded registry: 16 connected devices × 64 controls.
IDs up to 63 bytes and names up to 127 bytes of UTF-8 excluding NUL. Tokens
1..2147483647 are exhausted rather than recycled. These are implementation
limits, not historical Player restrictions. No implicit normalization:
finite values must fit the specified closed interval.

## C89 API

| Function | Purpose |
| --- | --- |
| [fvm_game_input_set_available](FVM_GAME_INPUT_SET_AVAILABLE.md) | Declare whether this context has a host controller provider. |
| [fvm_game_input_status](FVM_GAME_INPUT_STATUS.md) | Read host availability together with the connected device count. |
| [fvm_game_input_attach](FVM_GAME_INPUT_ATTACH.md) | Register one connection and copy its immutable descriptors and initial values. |
| [fvm_game_input_detach](FVM_GAME_INPUT_DETACH.md) | Remove one live connection, compacting enumeration order. |
| [fvm_game_input_set_usable](FVM_GAME_INPUT_SET_USABLE.md) | Mark a connected token usable or unavailable without detach. |
| [fvm_game_input_get_usable](FVM_GAME_INPUT_GET_USABLE.md) | Query live usability independently of provider support. |
| [fvm_game_input_device_at](FVM_GAME_INPUT_DEVICE_AT.md) | Copy the device at a current enumeration index. |
| [fvm_game_input_device_info](FVM_GAME_INPUT_DEVICE_INFO.md) | Copy device metadata using its stable connection token. |
| [fvm_game_input_control_at](FVM_GAME_INPUT_CONTROL_AT.md) | Copy a control descriptor and last accepted numeric value. |
| [fvm_game_input_publish](FVM_GAME_INPUT_PUBLISH.md) | Publish a complete coherent device sample without entering guest execution. |
| [fvm_game_input_get_sampling](FVM_GAME_INPUT_GET_SAMPLING.md) | Query effective enabled and requested interval in ms. |
| [fvm_game_input_offer](FVM_GAME_INPUT_OFFER.md) | Offer a timestamped raw snapshot for VM scheduling. |

## Usage sequence

1. Open a permitted controller using the host OS API.
2. Declare support and attach a device with its ID, descriptors and initial samples.
3. If sampling becomes unavailable without detach, set usable=0; set usable=1 on recovery.
4. Publish already sampled controls through [`fvm_game_input_publish`](../include/flashvm/game_input.h#L116), or offer raw values for the VM scheduler; avoid mixing the paths.
5. Use connection tokens, not enumeration indices, for reads and detach.
6. Disable the provider at shutdown. Context destruction automatically releases copied state.

[Source-built C90 test](../tests/game_input.c) is a headless exercise of all
operations, two contexts, bounds, transactional rejection, string copying,
reconnection and token retirement. No physical device was tested.

[Historical GameInput API](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInput.html)
· [FP11.8 announcement](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)
· [R24](SWF13_3D_ROADMAP.md).

**0.2783:** [AVM2 GameInput polling](AVM2_GAME_INPUT.md) — FP11.8/SWF21, three classes, identity, enabled and samples; events, caching and OS ports remain open.
**0.2784:** [Typed GameInputEvent](AVM2_GAME_INPUT.md) — fourth FP11.8/SWF21 class, device, three constants, clone, explicit AS3 dispatch and GC; automatic host delivery, CHANGE, caching and OS ports remain open.

**0.2785:** [Automatic GameInput lifecycle](AVM2_GAME_INPUT.md) — owner-poll deviceAdded/deviceRemoved, weak sources, stable identity and coalesced snapshots; DEVICE_UNUSABLE, CHANGE, sampleInterval, caching and OS ports remain open.

**0.2786:** [GameInput control CHANGE](AVM2_GAME_INPUT.md) — one event per changed enabled control per tick, including changes returning to the original value; fresh samples deferred, disable resets; DEVICE_UNUSABLE, sampleInterval, caching and OS ports remain open.

**0.2787:** [GameInput usability events](AVM2_GAME_INPUT.md) — explicit native usability state without detach, typed DEVICE_UNUSABLE, stable identity and enable recovery; sampleInterval, caching, full historical event order and OS ports remain open.

**0.2788:** [GameInput sampling](AVM2_GAME_INPUT.md) — enabled sampleInterval int, bounded monotonic raw offers, latest frame sample at zero and rate-limited positive offers, unchanged direct publication; caching and OS ports remain open.

**0.2789:** [GameInput caching](AVM2_GAME_INPUT.md) — start/stop/get, up to 32000 bytes per token, selected IDs, binary64/NaN, endian/append, transactional draining; physical adapters and exact historical comparison remain open.

**0.2790:** [SDL2 GameInput host](GAME_INPUT_SDL.md) — visible standalone player, raw axes/buttons/hats, hotplug, owner sampling and balanced SDL ownership; virtual joystick test, physical devices and other hosts remain open.

**0.2791:** [SDL2 guest integration](GAME_INPUT_SDL.md#end-to-end-guest-check-02791) — lock coherent discovery/sample reads; virtual SDL to real ABC lifecycle, CHANGE, frame/interval sampling, ByteArray cache, GC and reconnect in SWF21/24 and both engines.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_game_input_attach` | function | [include/flashvm/game_input.h:67](../include/flashvm/game_input.h#L67) |
| `fvm_game_input_control_at` | function | [include/flashvm/game_input.h:104](../include/flashvm/game_input.h#L104) |
| `fvm_game_input_detach` | function | [include/flashvm/game_input.h:73](../include/flashvm/game_input.h#L73) |
| `fvm_game_input_device_at` | function | [include/flashvm/game_input.h:94](../include/flashvm/game_input.h#L94) |
| `fvm_game_input_device_info` | function | [include/flashvm/game_input.h:99](../include/flashvm/game_input.h#L99) |
| `fvm_game_input_get_sampling` | function | [include/flashvm/game_input.h:125](../include/flashvm/game_input.h#L125) |
| `fvm_game_input_get_usable` | function | [include/flashvm/game_input.h:87](../include/flashvm/game_input.h#L87) |
| `fvm_game_input_offer` | function | [include/flashvm/game_input.h:137](../include/flashvm/game_input.h#L137) |
| `fvm_game_input_publish` | function | [include/flashvm/game_input.h:116](../include/flashvm/game_input.h#L116) |
| `fvm_game_input_set_available` | function | [include/flashvm/game_input.h:52](../include/flashvm/game_input.h#L52) |
| `fvm_game_input_set_usable` | function | [include/flashvm/game_input.h:82](../include/flashvm/game_input.h#L82) |
| `fvm_game_input_status` | function | [include/flashvm/game_input.h:57](../include/flashvm/game_input.h#L57) |
<!-- source-links:end -->
