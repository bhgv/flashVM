# GameInput polling (FP11.8 / SWF21)

[Русская версия](AVM2_GAME_INPUT.ru.md)

FlashVM v0.2783 connects the [portable native controller registry](GAME_INPUT_HOST.md)
to ActionScript 3. GameInput, GameInputDevice and GameInputControl are admitted
by the calling ABC plan from FP11.8/SWF21, including the selected API ceiling.
The shared runtime/compiler catalogue rejects older imported names; a borrowed
class, instance or bound method cannot bypass the caller's admission.

## Implemented subset

| Class | Static / instance | Public traits |
| --- | --- | --- |
| GameInput | static | isSupported, numDevices, getDeviceAt(index:int) |
| GameInput | instance | constructor(), EventDispatcher base |
| GameInputDevice | instance | id, name, numControls, enabled (read/write), getControlAt(index:int) |
| GameInputControl | instance | id, device, minValue, maxValue, value, EventDispatcher base |

Indices are zero-based. Out of range gives RangeError (reference error ID
2006); direct construction of a device/control is rejected. Fixed traits are
read-only except enabled. Invalid argument count raises ArgumentError.
The initial enabled flag is false, and value throws IOError on a disabled or
disconnected parent. A disconnected device cannot be reenabled. Metadata
and the descriptor/control references remain readable while a guest retains
the old object. The context owns exactly one device identity per currently
connected token, and each device owns stable control identities. Guest
objects do not store borrowed host pointers. Rooting of live devices both
survives GC and ends on detach/disable; the collector can then reclaim
unreferenced cycles. Strings are copied into the managed heap.

The native host chooses the sampling rate and publishes complete snapshots.
The polling path reads the most recently accepted host snapshot only when
the device is enabled. No synthetic change event is generated yet.

## Typical AS3 use

```actionscript
import flash.ui.GameInput;
import flash.ui.GameInputDevice;
import flash.ui.GameInputControl;

if (GameInput.isSupported && GameInput.numDevices > 0) {
    var pad:GameInputDevice = GameInput.getDeviceAt(0);
    pad.enabled = true;
    if (pad.numControls > 0) {
        var axis:GameInputControl = pad.getControlAt(0);
        trace(axis.id, axis.value);
    }
}
```

This snippet requires a host that has declared support and attached a device.
It illustrates the supported contract; the independent executable regression
constructs original ABC without relying on an external AS3 SDK.

## Event class (0.2784)

GameInputEvent is a final Event subclass admitted at the same FP11.8/SWF21
boundary. Its constructor takes type:String, optional bubbles=false,
cancelable=false and device:GameInputDevice=null. The read-only device field
rejects incompatible payloads with TypeError. DEVICE_ADDED, DEVICE_REMOVED
and DEVICE_UNUSABLE are the strings deviceAdded, deviceRemoved and
deviceUnusable respectively. Older callers cannot resolve or construct the
class, or read its new field and constants through borrowed objects; base
Event methods are preserved. The managed device reference survives detach;
clone preserves the concrete type and reference. toString uses the shared
event formatter; exact historical formatting remains unverified. Explicit
dispatchEvent invokes AS3 handlers through the existing EventDispatcher.

[GameInputEvent reference](https://airsdk.dev/reference/actionscript/3.0/flash/events/GameInputEvent.html)
· [implementation](../src/avm2/payload_events.cpp) ·
[event regression](../tests/avm2_game_input_event_test.inc).

## Not yet implemented

Automatic OS/SDL gamepad adapters and host-driven DEVICE_ADDED,
DEVICE_REMOVED, DEVICE_UNUSABLE and CHANGE delivery, historical attach/removal dispatch order, sampleInterval scheduling,
sample caching to ByteArray, dynamic control extensions, and complete
historical exception-ID/driver comparison. The native registry limits are our
bounded implementation choices, not Flash Player's hardware limits.

## Verification

[ABC fixture](../tests/avm2_game_input.cpp) covers 48 combinations: SWF20/21/24,
AUTO/FP11.7/FP11.8/FP13, two root orders and interpreter/native JIT.
It checks class admission, reflection, borrowed calls, stable identities,
range/type errors, enable, live snapshots, disconnect and reconnect, and
traced-string GC, including cache retention without local device roots. The 0.2784 checks
cover admission, typed construction, clone, explicit AS3 listener dispatch
and retention of a detached device through a live event.
[Native host fixture](../tests/game_input.c) checks isolation and bounds;
[API catalogue](../tests/avm2_api_profiles.cpp) adds 360 exact GameInput gates;
[compiler](../../disVM/compiler/test_as3_target.c) verifies older imports are
rejected with and without ZWS.

Historical [FP11.8 announcement](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)
· [GameInput](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInput.html)
· [device](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInputDevice.html)
· [control](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInputControl.html).
