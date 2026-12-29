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
| GameInputDevice | static | MAX_BUFFER_SIZE |
| GameInputDevice | instance | id, name, numControls, enabled and sampleInterval (read/write), getControlAt(index:int), startCachingSamples, getCachedSamples, stopCachingSamples |
| GameInputControl | instance | id, device, minValue, maxValue, value, EventDispatcher base |

Indices are zero-based. Out of range gives RangeError (reference error ID
2006); direct construction of a device/control is rejected. Fixed traits are
read-only except enabled and sampleInterval. Invalid argument count raises ArgumentError.
The initial enabled flag is false, and value throws IOError on a disabled or
disconnected parent. A disconnected device cannot be reenabled. Metadata
and the descriptor/control references remain readable while a guest retains
the old object. The context owns exactly one device identity per currently
connected token, and each device owns stable control identities. Guest
objects do not store borrowed host pointers. Rooting of live devices both
survives GC and ends on detach/disable; the collector can then reclaim
unreferenced cycles. Strings are copied into the managed heap.

The host can publish complete already sampled snapshots, or supply raw
controller offers to the VM scheduler described below.
The polling path reads the most recently accepted host snapshot only when
the device is enabled. Frame-coalesced CHANGE delivery is described below.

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

## Automatic connection events (0.2785)

After registering deviceAdded/deviceRemoved listeners, the normal owner
loop ([`fvm_advance`](../include/flashvm/flashvm.h#L97), including a zero-duration advance, or direct service
poll [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L51)) compares a live connection snapshot with
each GameInput's previously reported state. Host attach/detach never enter
guest code. The first subscribed poll announces already connected devices;
repeat unchanged snapshots emit nothing. Removals precede additions, in
token and enumeration order respectively; sources run oldest first.
A transition is recorded before its listener starts. Host changes from a
callback are visible at the next poll. VM pause defers delivery.

The native observer is weak; each source owns a private managed snapshot of
at most 16 devices. A removed device preserves its metadata, not live samples,
and the event carries the identity returned by getDeviceAt before removal.
Provider shutdown reports removals. A poll without listeners drops the
source's reported state. Unreachable sources can be collected even with
registered listeners. Connections wholly between polls coalesce away:
this is snapshot reconciliation, not a complete historical hotplug journal.
The native device limit is unchanged.

[Implementation](../src/avm2/game_input_events.cpp) ·
[automatic delivery regression](../tests/avm2_game_input_hotplug_test.inc).

## Control CHANGE delivery (0.2786)

Every accepted host publication marks the controls whose value changed, even
if later samples return to the original value. A rejected or identical
publication marks nothing. At the end of each actual movieclip tick, after
ExitFrame and before connection-service polling, the owning VM delivers one
non-bubbling, non-cancelable Event.CHANGE per changed enabled control, in
connection order and then control index order. The target is the stable
GameInputControl object; reading value in a listener obtains the latest
accepted sample. Zero-duration service polls and load-only frame projections
do not deliver CHANGE. A paused VM defers the batch.

Native storage has two flags per control: changes since capture and captured
changes not yet attempted. The boundary captures all live changes before
calling any guest handler. A callback's new publications therefore cannot join
the current batch. Undelivered marks after a paused or failed batch survive
to the next tick. A disabled device's changes are ignored; transitioning
enabled in either direction discards both flag sets, including a disable/enable
cycle from a listener. Repeated enabled=true is not a transition. A detached
token cannot deliver to its replacement. Without a listener the change is
consumed without allocating an Event. No public host C ABI change.

[Frame dispatch](../src/avm2/game_input_events.cpp) ·
[native capture](../src/multimedia/input/game_input.cpp) ·
[ABC and capture regression](../tests/avm2_game_input_changes_test.inc).

## Temporary device unavailability (0.2787)

The portable host can explicitly mark an attached token unreadable through
[fvm_game_input_set_usable](FVM_GAME_INPUT_SET_USABLE.md). The next subscribed
owner poll reports a typed GameInputEvent.DEVICE_UNUSABLE with the same device
object. A newly connected unavailable device reports DEVICE_ADDED followed
by DEVICE_UNUSABLE. A repeated unavailable snapshot produces no duplicates.
Recovery clears the reported flag without disconnect/reconnect events;
a subsequent loss is reported again. A complete loss and recovery between
polls coalesces away. Each GameInput source holds at most 16 extra Boolean
records, released on detach or an unsubscribed poll. The source remains weak.

The physical connection remains in numDevices and getDeviceAt. Its metadata
stay readable; enabled reports the effective state (requested enabled AND
host usable), and value throws IOError while unusable. The guest can change
its requested enabled flag while the host is unavailable. On recovery that
requested state applies; the last accepted sample is retained until a fresh
publication. Host changes in either direction clear dirty and pending CHANGE
flags, and sample publication while unavailable returns UNSUPPORTED.
Provider shutdown and actual detach still deliver DEVICE_REMOVED.

The reference describes DEVICE_UNUSABLE for a Windows driver in use by
another application. FlashVM exposes a platform-independent host signal
rather than detecting Windows contention itself. Enumeration, ordering of
initial added/unusable events, and enable recovery are explicit FlashVM
choices pending historical runtime comparison.

[Implementation](../src/avm2/game_input_events.cpp) ·
[Guest regression](../tests/avm2_game_input_unusable_test.inc).

## Sampling interval and raw offers (0.2788)

GameInputDevice.sampleInterval is a caller-admitted read/write int in
milliseconds, default zero. Assignment coerces to int; a negative result
raises RangeError and an effectively disabled device raises Error. The
readable requested interval is retained with a disconnected guest object.
The host can query effective enabled and interval through
[fvm_game_input_get_sampling](FVM_GAME_INPUT_GET_SAMPLING.md).

For VM-scheduled sampling, offer complete raw controller values with
[fvm_game_input_offer](FVM_GAME_INPUT_OFFER.md). The host supplies a finite
nonnegative monotonic timestamp in milliseconds, nondecreasing per token;
errors leave all state unchanged. Zero interval keeps only the newest
offer until an actual movieclip tick, just before change capture, not a
zero-time service poll. Positive interval accepts the first offer and then
one only when elapsed time since the last accepted offer reaches the
interval. More than one accepted sample can occur per frame, but the
existing CHANGE coalescing remains. The interval is anchored to actual
accepted offers; missing polls do not synthesize samples.

Changing the interval resets the acceptance anchor and discards any
unsampled raw offer, without resetting captured CHANGE events. Reassigning
the same interval does not reset timing. Actual enable/usability transitions
also reset the anchor, pending raw values and changes, not the monotonic
last-offer clock or the latest accepted value. A detached token loses all
native state. The raw path requires effective enabled; direct
[fvm_game_input_publish](FVM_GAME_INPUT_PUBLISH.md) remains an immediate
already-sampled host API and does not obey the interval. Do not mix the
two paths in a normal adapter; a direct publication replaces any pending
raw frame offer.

The scheduler does not open devices or start a native polling thread:
the host must offer real values frequently enough. Zero interval samples
only on frames with a fresh offer. The exact timing relative to historical
frame script phases requires a reference runtime comparison.

[Native scheduler](../src/multimedia/input/game_input_sampling.cpp) ·
[ABC timing regression](../tests/avm2_game_input_sampling_test.inc).

## Cached samples (0.2789)

GameInputDevice.MAX_BUFFER_SIZE (32000) and three methods use the same
FP11.8 caller gate:

- `startCachingSamples(numSamples:int, controls:Vector.<String>):void`
  creates a new empty ring of numSamples rows. The vector selects exact
  control IDs in output order (1..64, duplicate IDs permitted). Unknown
  or null IDs and empty selections give ArgumentError, the wrong vector
  type gives TypeError, nonpositive row counts give RangeError.
- `stopCachingSamples():void` stops capture, retaining unread rows.
- `getCachedSamples(data:ByteArray, append:Boolean=false):int` drains
  rows from oldest to newest and returns their count, not the double count.

Every accepted complete sample of an effectively enabled device records a
row, even if all values match the previous one. Overflow replaces oldest
rows. Full ring size is numSamples × control count × 8 bytes, capped at
32000 bytes per device; total retained ring data also respects the
configured context memory limit if set. Allocation failure or exceeding
a cap in startCachingSamples raises MemoryError and preserves the old ring.

Each output cell is an eight-byte IEEE binary64 in the ByteArray's endian.
The first retrieved row is always absolute; cells unchanged from the
previous row are subsequently encoded as NaN. Each retrieved block is
therefore independently decodable, including after overwrite or draining.
append=false replaces the whole buffer (empty if no rows); append=true
writes at the end regardless of the initial position. On success position
is at the end and unread rows are consumed. An active ring keeps capturing;
a stopped ring is released after draining. Output failure (for example
the domainMemory minimum) preserves both ByteArray contents/cursor and
unread samples.

Example (after enabling a device):

```actionscript
import flash.utils.ByteArray;
var ids:Vector.<String> = new Vector.<String>();
ids.push(pad.getControlAt(0).id);
pad.startCachingSamples(120, ids);
// After several frames:
var data:ByteArray = new ByteArray();
var rows:int = pad.getCachedSamples(data);
data.position = 0;
for (var i:int = 0; i < rows; ++i) {
    trace(data.readDouble()); // NaN means the previous value.
}
pad.stopCachingSamples();
```

start/get on a disabled or unavailable token raise IOError; stop raises
Error. Disable or temporary unavailability pauses capture without losing
unread rows, while detach, provider shutdown and context destruction free
the ring. Null ByteArray arguments raise ArgumentError and incompatible
types raise TypeError. Historical accounting of MAX_BUFFER_SIZE (bytes or
other units), duplicate IDs, ring retention across stop/recovery and exact
error IDs still require a reference runtime comparison; the above is the
bounded FlashVM contract.

[Native ring](../src/multimedia/input/game_input_cache.cpp) ·
[AVM2 methods](../src/avm2/game_input_cache.cpp) ·
[ABC regression](../tests/avm2_game_input_cache_test.inc).

## Not yet implemented

The [SDL2 provider](GAME_INPUT_SDL.md) is available in standalone playback since 0.2790.

Other OS adapters, physical-device acceptance, exact historical connection and usability
dispatch order, dynamic control extensions, and complete
historical exception-ID/driver comparison. The native registry limits are our
bounded implementation choices, not Flash Player's hardware limits.

## Verification

[ABC fixture](../tests/avm2_game_input.cpp) covers 48 combinations: SWF20/21/24,
AUTO/FP11.7/FP11.8/FP13, two root orders and interpreter/native JIT.
It checks class admission, reflection, borrowed calls, stable identities,
range/type errors, enable, live snapshots, disconnect and reconnect, and
traced-string GC, including cache retention without local device roots. The 0.2784 checks
cover admission, typed construction, clone, explicit AS3 listener dispatch
and retention of a detached device through a live event. 0.2785 tests automatic
notifications for two sources, weak source lifetime, resubscription, provider
shutdown and coalescing of a transient connection. 0.2786 adds two-axis CHANGE,
round-trip values, zero polls, GC, pause, listener removal, disable/re-enable
from an AS3 callback, malformed snapshots, detach, and native capture isolation.
0.2787 tests two subscribers (one only DEVICE_UNUSABLE), initial loss, repeated
loss, recovery, effective enabled, unchanged identity, GC and pending CHANGE
cancellation. 0.2788 checks raw timing, frame coalescing, rate boundaries,
invalid and reordered offers, caller admission, pause and transition reset.
0.2789 checks selected order, overwrite, NaNs, endian, append, drain, stop,
the 32000-byte boundary, type and admission errors, and domainMemory failure.
[Native host fixture](../tests/game_input.c) checks isolation and bounds;
[API catalogue](../tests/avm2_api_profiles.cpp) adds 360 exact GameInput gates;
[compiler](../../disVM/compiler/test_as3_target.c) verifies older imports are
rejected with and without ZWS.

Historical [FP11.8 announcement](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)
· [GameInput](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInput.html)
· [device](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInputDevice.html)
· [control](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInputControl.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_game_input_get_sampling` | function | [include/flashvm/game_input.h:125](../include/flashvm/game_input.h#L125) |
| `fvm_game_input_offer` | function | [include/flashvm/game_input.h:137](../include/flashvm/game_input.h#L137) |
| `fvm_game_input_publish` | function | [include/flashvm/game_input.h:116](../include/flashvm/game_input.h#L116) |
| `fvm_game_input_set_usable` | function | [include/flashvm/game_input.h:82](../include/flashvm/game_input.h#L82) |
<!-- source-links:end -->
