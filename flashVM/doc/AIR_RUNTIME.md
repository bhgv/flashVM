# Standalone AIR movies

[Stateful stack modules](NATIVE_MODULE_STACK.md).

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md)

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.md) binds the verified ANE library pair to host callbacks.

[Build AS3 for AIR](../../tools/native-as3/README.md) with `--air-swf-version`. The [AIR 51 example](../examples/actionscript/air51_bytes/AirBytesMovie.as) decodes 00FF8041, prints AP+AQQ== and overwrites two bytes at position 1. The result is 00010241. Both prefix and suffix checks return true. The [runner](../tests/avm2_timeline.cpp) accepts `--reference-air 51 movie.swf expected.trace.txt 1` for one frame, loads with [fvm_air_load_memory](../include/flashvm/air.h#L45) and checks both engines. ABC 47.16 and float emission remain open.

[SWL 0.3.57](../../linker/swl_link_abc_movie_ex.md) packages ABC 46.16 for AIR 33.1 (SWF 44), 50 and 51. Load it through the matching AIR profile.

[Русский](AIR_RUNTIME.ru.md) · [Roadmap](AIR_COMPATIBILITY_ROADMAP.md) · [Player](SWF43_SUBSET.md)

**0.2925 · R55.** [FRE collections](FRE_ADAPTER.md#collections): Array/Vector length and indexed access, distinct roots for extracted objects; tests for sparse indices, typing, fixed size, GC and budgets.

**0.2923 · R55.** [BitmapData acquisition](FRE_ADAPTER.md#bitmap) from C: ARGB32 with exact rectangle marking and no direct VM pointer. AIR SWF 51 tests cover JIT, interpreter, memory budget, rollback and lock/unlock. Full AIR ExtensionContext and arbitrary ANE compatibility remain open.

**0.2921 · R55.** [Edit an AVM2 ByteArray in a local FRE callback](FRE_ADAPTER.md#byte-array). Fixed-size copy and explicit release. Shared Worker storage, arbitrary objects and foreign SDK binaries remain outside this adapter.

**0.2902** · [R55 · Retain ActionScript values across FRE calls](FRE_ADAPTER.md#script-data). Each context keeps a private copy of one primitive. Each callback receives a fresh token, including the finalizer after VM teardown. The native pointer is independent. Objects and arrays remain unsupported.

**0.2903** · [R55 · Asynchronous FRE events for AVM2](FRE_ADAPTER.md#status). An extension thread posts two UTF-8 strings using a token. The owner reads an event in C or delivers it as an AVM2 StatusEvent. The host chooses the dispatcher. ExtensionContext class binding and automatic AIR event pumping remain open.

**0.2904** · [R55 · Exact 32-bit integers in FRE](FRE_ADAPTER.md#integers). FlashVM stores integers as Number and preserves all 32 bits. Reads also accept Boolean as 0 or 1. A fraction, NaN, infinity or an out-of-range value is rejected without changing the result.

<a id="fre"></a>
## v0.2901 · R55 · FRE callbacks and revocable functions

[R55 · FRE callbacks and revocable functions](FRE_ADAPTER.md)

The host supplies trusted code directly. Initializers, named tables and finalizers integrate with existing Function objects. Number, Boolean, String, null and native context data are available. ExtensionContext binding, events, ByteArray and BitmapData locking and loading foreign ABIs remain open.

<a id="ane-library"></a>
## v0.2899 · R55 · Read the selected ANE libraries

[R55 · Read the selected ANE libraries](FVM_ANE_READ_LIBRARY.md)

The host matches an ID and platform against the descriptor in the same archive, then obtains the ActionScript library or native image. SWF inspection checks the AVM2 profile and ABC. ELF64 and PE checks cover header structure and target architecture. Success does not establish trust, exports or FRE compatibility.

<a id="ane-metadata"></a>
## v0.2898 — Select ANE platform metadata

After container inspection, the host can [select exact platform metadata](FVM_ANE_SELECT_PLATFORM.md). Borrowed ID, version, name and native-field slices do not grant execution. The complete supported XML subset is checked; entities, DTD and duplicate platforms are rejected. Request default explicitly. ABI matching, library validation, FRE and ExtensionContext are open.

<a id="ane-container"></a>
## v0.2897 — ANE container inspection

The host can [read the XML descriptor](FVM_ANE_READ_DESCRIPTOR.md) from a ZIP32 ANE without loading code or extracting files. Stored and raw DEFLATE are supported with CRC, bounded framing and duplicate exact path rejection. XML parsing, platform/ABI selection, FRE and ExtensionContext are still pending. The native FlashVM format is unchanged.

<a id="roots"></a>
## v0.2854 — Explicit AIR roots for SWF44, SWF50 and SWF51

The embedding host selects one runtime family for one application root. The ordinary Player loader continues to reject all three versions. These are original SWF fixtures with ABC 46.16, independent of any vendor package. The SDK build, application descriptor and permissions are separate inputs for the host. A header does not grant filesystem, network or device access.

| Selector | Required SWF | Shared native ceiling |
| --- | --- | --- |
| [FVM_AIR_33_1](../include/flashvm/air.h#L19) | 44 | FP32 |
| [FVM_AIR_50](../include/flashvm/air.h#L20) | 50 | FP32 |
| [FVM_AIR_51](../include/flashvm/air.h#L21) | 51 | FP32 |

### C89 walkthrough

Include `flashvm/air.h` and the normal standard and movieclip headers. With a fresh owner context, borrowed data of size bytes and a trusted [FVM_AIRProfile](../include/flashvm/air.h#L17) profile, the following performs a dry run and then installs the movie.

```c
FVM_SWFInfo info;
FVM_Object *root = NULL;
FVM_Result status;
info.struct_size = sizeof(info);
status = fvm_air_inspect(profile, data, size, FVM_SWF_DEFAULT_LIMIT, &info);
if (status == FVM_OK) {
    status = fvm_air_load_memory(context, profile, data, size);
}
if (status == FVM_OK) {
    status = fvm_standard_install(context);
}
if (status == FVM_OK) {
    status = fvm_swf_root(context, &root);
}
if (status == FVM_OK) {
    status = fvm_movieclip_advance(context, root, 1);
}
```

Inspection is optional. It checks lengths, tag structure, ABC and linking without executing the movie. Its limit must be positive and at most [FVM_SWF_DEFAULT_LIMIT](../include/flashvm/swf.h#L15). The loader independently applies the runtime budget. Both check input and decoded length. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers an invalid selector, parameters or malformed data. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) covers budget exhaustion. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) covers mismatched profiles, unknown envelopes and unimplemented ABC versions. Preserve input until return. A failed inspection preserves info. A rejected load preserves the previous root.

The domain and clip retain the actual version. The host can lower the common Player API ceiling before loading. Further ordinary child loads still follow Player rules. No mapping is assigned to SWF45–49. AIR package extraction, application descriptor processing, encrypted envelopes, AIR-specific child and worker admission and ABC 47.16 float remain pending. See `tests/air_profiles.cpp` for direct, zlib and LZMA examples and replacement back to SWF43.

<a id="binary-text"></a>
## v0.2855 — AIR 51 ByteArray Base64 and hex

A calling SWF51 domain loaded through [fvm_air_load_memory](../include/flashvm/air.h#L45) gains six [ByteArray](https://airsdk.dev/reference/actionscript/3.0/flash/utils/ByteArray.html) methods. The common Player API ceiling is separate. An older caller cannot use borrowed ByteArray instances, classes or bound methods to obtain these codecs.

```as3
var bytes:ByteArray = ByteArray.createFromHexString("00FF8041");
trace(bytes.toBase64());            // AP+AQQ==
bytes.position = 1;
trace(bytes.writeBase64("AQI="));   // 2
trace(bytes.toHexString());         // 00010241
```

- Static createFromBase64(text) and createFromHexString(text) start an empty ByteArray with the current default encoding and write the decoded bytes. Position ends at length.
- writeBase64(text) and writeHexString(text) overwrite at position, keep the remaining suffix, zero-fill a gap on a nonempty write and return the byte count. Empty input writes zero bytes.
- toBase64() and toHexString() encode the whole buffer without moving position. Shared storage uses a stable snapshot. Aliases retain independent cursors.

The [C codec](BINARY_TEXT.md) accepts canonical padded Base64 and even-length hexadecimal in either case. Encoded hex is uppercase. Invalid text, including embedded NUL, raises ArgumentError before mutation. Null inputs raise TypeError. Conversion uses the ByteArray memory and native work limits. See `tests/avm2_air_binary_text.cpp` for reflection, shared writes and mixed-domain tests. These hand-assembled ABC 46.16 fixtures exercise service bindings independently of the AIR compiler.

<a id="native-leases"></a>
## v0.2856 — Revoking a native callback

Use [native_lease.h](../include/flashvm/native_lease.h) for a trusted local module. Call from the context owner thread. Set struct_size to sizeof([FVM_NativeApiV2](../include/flashvm/native_lease.h#L66)) and request the exact version and core ABI. A size or output error returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). A version or ABI mismatch returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). The output changes only on success. Use api.v1 for existing operations.

Pass a nonempty name and its byte count, a callback, borrowed host data and an optional same-context capture to [fvm_native_lease_register](../include/flashvm/native_lease.h#L26). The name may contain zero bytes. Keep the token for this registration. On allocation failure [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) preserves the previous binding and token. A replaced registration can still be invoked through a saved Function and keeps its capture alive.

```c
#include "flashvm/native_lease.h"

FVM_Result install(FVM_Context *owner, FVM_NativeFunction callback,
                   void *host, FVM_NativeLease *token)
{
    FVM_NativeApiV2 api = {0};
    FVM_Result status;
    api.struct_size = sizeof(api);
    status = fvm_native_api_query_v2(FVM_NATIVE_API_VERSION_2, FVM_ABI_VERSION, &api);
    if (status != FVM_OK)
    {
        return status;
    }
    return api.lease_register(owner, "host.log", 8, callback, host, NULL, token);
}
```

Before releasing host data, call [fvm_native_lease_revoke](../include/flashvm/native_lease.h#L48)(owner, token) or api.lease_revoke. On [FVM_OK](../include/flashvm/flashvm.h#L44) the core removes just this generation, drops the capture root and prevents all saved wrappers from entering the host. Their direct invocation now returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Name lookup resumes its usual missing-name behavior unless a replacement exists. A stale or foreign token returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Zero, mutation during GC or teardown, and revocation during an active call, including recursion, return [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Retry after the call has unwound on the owner thread.

Keep the module and borrowed data live until successful revocation or completed context destruction. Separately drain all other routes including v1 callbacks, finalizers and asynchronous work. This local ID cannot be sent as a remote authorization. Dynamic loading, module-wide unloading and FRE remain open. See [C89 scenarios](../tests/native_lease.c) and [allocation failures](../tests/global_native_replacement_allocation.cpp).

<a id="capture-access"></a>
## v0.2857 — AIR capture permissions

Read the static permissionStatus property of flash.media.Camera or flash.media.Microphone in a SWF44, 50 or 51 root. These AIR 24 properties are separate from the common Player API ceiling. FlashVM maps the current host decision to two values. An active source for this caller gives "granted". An absent, revoked or differently scoped source gives "denied". The getter never opens a device, calls a guest getter, requests OS consent or changes the grant.

```actionscript
import flash.media.Camera;
import flash.media.Microphone;

if (Camera.permissionStatus == "granted") {
    trace(Camera.names);
}
trace(Microphone.permissionStatus);
```

The host must first obtain platform permission. At an owner safe point use [fvm_avm2_set_camera_source_for_movie](../include/flashvm/avm1_camera.h#L50) or [fvm_avm2_set_microphone_source_for_movie](../include/flashvm/avm1_microphone.h#L43) with a trusted HTTP(S) movie URL. The exact URL is checked on each read. A changed URL immediately changes the effective access. The legacy [fvm_avm1_set_camera_source](../include/flashvm/avm1_camera.h#L34) and [fvm_avm1_set_microphone_source](../include/flashvm/avm1_microphone.h#L27) grant access to the entire context with a non-null name and revoke the corresponding source with NULL. Never infer platform consent from an installed device.

Assignments raise ReferenceError 1074. Ordinary Player callers including children get 1069 on read and 1056 on write. The [36 mixed-domain scenarios](../tests/avm2_capture_origin.cpp) check both engines, URL changes, replacement, revocation, GC and consistency with names and acquisition. Pending work includes the PermissionStatus class, additional states, requestPermission, permission events and native dialogs. No SDK binary comparison or physical device run.

[Camera](https://airsdk.dev/reference/actionscript/3.0/flash/media/Camera.html#permissionStatus) · [Microphone](https://airsdk.dev/reference/actionscript/3.0/flash/media/Microphone.html#permissionStatus) · [PermissionStatus](https://airsdk.dev/reference/actionscript/3.0/flash/permissions/PermissionStatus.html)

<a id="native-group"></a>
## v0.2858 — Revoking a group before module unload

Use [fvm_native_lease_revoke_many](../include/flashvm/native_lease.h#L61) on the owner thread. The host supplies a stable array of distinct live registrations belonging to the same context. Pass NULL only with zero count. An empty batch succeeds on an available owner. This host function leaves both negotiated table layouts unchanged.

```c
#include "flashvm/native_lease.h"

FVM_Result detach_pair(FVM_Context *owner, FVM_NativeLease a, FVM_NativeLease b)
{
    FVM_NativeLease group[2];
    group[0] = a;
    group[1] = b;
    return fvm_native_lease_revoke_many(owner, group, 2);
}
```

The core checks the complete group before detaching anything. It allocates no memory and calls no host code. A foreign or stale ID gives [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). A duplicate, zero, busy registration, invalid owner state or missing nonempty array gives [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). On failure every registration and captured root remains live. On [FVM_OK](../include/flashvm/flashvm.h#L44) saved function values cannot enter these callbacks again, even when a new library takes the same names. Do not unload a module on a failed detach.

On Linux, build flashvm_tests_native_unload and run `ctest -R '^flashvm_tests_native_unload$' --output-on-failure` in the test build directory. The [trusted module](../tests/native_unload/module.c) has no link dependency on the VM. Its [test host](../tests/native_unload/host.c) runs 32 load/close cycles with an AVM1 global holding an old Function. During execution the callback attempts to remove the group and must fail without affecting the first function. After dlclose both engines call the saved wrapper and get [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). RTLD_NOLOAD checks removal on platforms providing that flag. A separate [C89 test](../tests/native_lease.c) covers foreign owners, collisions, GC and rollback.

This fixture owns every entry into its module. Hosts must separately quiesce v1 functions, finalizers, other contexts, background threads and pending work. There is no guest-controlled loader, remote token or binary package format here.

<a id="nullish"></a>
## v0.2859 — AS3 nullish coalescing and conditional member reads

The [AIR operators reference](https://airsdk.dev/reference/actionscript/3.0/operators.html) identifies these expressions as ActionScript 3.1, AIR 50. The [standalone C99 grammar](../../compiler/as3/frontend/grammar/expressions.atg) records both two-byte operator spans. The [project grammar](../../fir/v1/compiler/source-grammar/scalar.atg) and [FIR branches](../../fir/v1/compiler/lower_conditions.inc) compile a portable ABC 46.16 subset for existing targets. This choice adds no new opcode or Player API. Scalar teaching profiles do not enable these operators.

```actionscript
var missing:Object = null;
var current:Object = {value: 0};
trace(current?.value ?? 7);
trace(missing?.lookup(answer()) ?? 7);
```

The output is 0 followed by 7. The null receiver skips the lookup and the argument call. A live receiver uses ordinary public member access. A chain guards each explicitly marked receiver. The ?? operator tests its left value once with strict null and undefined comparisons. It evaluates the right operand only for those two values. Use parentheses for mixed boolean expressions. This implementation groups ?? left to right, below logical OR and above the conditional expression. Optional assignment, computed optional names and a vendor comparison of undefined receivers and mixed precedence remain open.

[Original document](../../disVM/compiler/examples/as3-target/nullish/TargetDocument.as3) · [Counted call](../../disVM/compiler/examples/as3-target/nullish/answer.as3) · [Compiler driver](../../disVM/compiler/tests_as3_target_playback.py) · [Runtime checks](../tests/avm2_zws.cpp).

SWF13 and SWF43 run in FWS, CWS and ZWS with and without a linked scene, optimization on and off. The interpreter and native x86-64 JIT compare all 20 trace entries. Each also replays private copies with synthetic SWF50 and SWF51 headers via explicit AIR loading. The compiler still emits Player targets through SWF43. These fixtures do not establish AIR SDK interoperability, float support or ABC 47.16.

<a id="native-workers"></a>
## v0.2862 — Module lifetime across worker contexts

A shared library may be mapped once and serve several independent contexts. Keep its code and all host-owned data live while any worker can still enter the module. Each owner installs its own callbacks through [the v2 table](NATIVE_API.md). Revoke them in that context, then join all workers, including stopped workers, before the final dlclose. A successful revocation in one context says nothing about another.

The Linux [worker test](../tests/native_unload/workers.c) starts from [the unload example](#native-group). Each of the 32 rounds keeps the original module active in the host, starts two suspended workers and requests a stop on a third before it runs. The latter observes the request and exits without installing callbacks. Active workers keep separate userdata, retain a Function in their own globals and submit a deliberately mixed pair of local and foreign tokens. A failed batch must preserve the callable local function. After revocation and GC both AVM1 engines reject the saved function. The host checks the joined results before destroying worker handles, verifies its own functions still work, then revokes and unloads. No object crosses heaps. The counts describe test coverage, not runtime limits.

These checks use one Linux x86-64 process. For separate processes use the existing [StyxRPC bridge](STYX_RPC.md) and [UniBus build](../../lib/libunibus/README.md#queue-tests). Local function pointers and lease numbers cannot authorize remote operations. Two-machine acceptance is still open.

### Worker and process checks

In the FlashVM test build run `ctest -R '^flashvm_tests_avm2_worker_values' --output-on-failure`. The [worker program](../tests/avm2_worker_values.cpp) uses SWF9 and SWF10 by default. Use `--worker-swf 43` for one Player version from 9 through 43. CTest runs each later version separately with a 30 second timeout. A trace checks the retained version, API selection and actual execution engine. The owner collects garbage between callbacks. The service-enabled Linux build passed 776 cases and the local build passed 426.

The [paired example](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md) exercises the AVM1 bridge. The [AVM2 live-cell tests](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#generated-cells) check bidirectional writes, stale revisions and lease lifetime through both transports. On Linux x86-64 all 303 enabled StyxRPC tests passed. Four independent Flex interface tests were disabled without the SDK. The separate generator suite adds 13 tests. DisVM passed 96 native workloads and 42 host checks. A separate run of all 35 Player headers passed 140 bidirectional cell exchanges (two engines and two transports per version). All processes ran on one machine.

<a id="permission-traits"></a>
## v0.2865 — AIR permission constants and trait visibility

The class [flash.permissions.PermissionStatus](https://airsdk.dev/reference/actionscript/3.0/flash/permissions/PermissionStatus.html) is available in explicitly admitted SWF44, 50 and 51 domains, independently of the common Player API ceiling. Its four static String constants are read-only and non-enumerable. The AIR reference introduces DENIED, GRANTED and UNKNOWN in AIR 24 and ONLY_WHEN_IN_USE in AIR 29. The corresponding [PermissionManager reference](https://airsdk.dev/reference/actionscript/3.0/flash/permissions/PermissionManager.html) identifies the unknown status string.

| Constant | Value | Meaning |
| --- | --- | --- |
| DENIED | denied | Access refused or unavailable. |
| GRANTED | granted | Access allowed. |
| ONLY_WHEN_IN_USE | onlyWhenInUse | OS grants access during use. |
| UNKNOWN | unknown | No permission decision yet. |

```actionscript
import flash.permissions.PermissionStatus;
import flash.media.Camera;

if (Camera.permissionStatus == PermissionStatus.GRANTED) {
    trace(Camera.names);
}
```

The [shared caller check](../src/avm2/air_permissions.hpp) drives static and reflective class lookup, capture member lookup and own-property/membership probes. A Player movie cannot obtain the AIR class by name or read its constants through a borrowed class object. A present permission trait reports true for hasOwnProperty and in, false for propertyIsEnumerable. A hidden trait reports false for all three probes, without raising an exception or touching hardware. Reads of hidden traits give ReferenceError 1069 and assignment 1056; assigning a present constant or capture status gives 1074.

The two capture properties continue to report only granted or denied from the existing host decision. The other constants are values for future APIs, not evidence of an OS permission request, foreground tracking or device access. PermissionManager, requestPermission, physical devices, compiler AIR-target catalogue and independent AIR SDK comparison remain open.

Run `ctest -R '^flashvm_tests_avm2_air_permissions$' --output-on-failure` in the FlashVM test build. The [original ABC fixture](../tests/avm2_air_permissions.cpp) checks class lookup, borrowed-class access, trait probes, errors, GC, and independent source grant/revocation with all three AIR headers in both engines.

<a id="native-table-v3"></a>
## v0.2866 — Negotiated local native table v3

The original v1 and v2 layouts, query symbols and core ABI are unchanged. Hosts and trusted C89 modules that need group revocation can negotiate [`FVM_NativeApiV3`](../include/flashvm/native_lease.h#L89) through [`fvm_native_api_query_v3`](../include/flashvm/native_lease.h#L106). Its complete nested v2 table retains v1, single-lease registration and revocation without changing their offsets in v2. The new `lease_revoke_many` entry points directly to the existing transactional batch operation, not a second registry. A module no longer needs a separately supplied pointer to that function.

```c
#include "flashvm/native_lease.h"

FVM_NativeApiV3 api = {0};
api.struct_size = sizeof(api);
if (fvm_native_api_query_v3(FVM_NATIVE_API_VERSION_3,
                           FVM_ABI_VERSION, &api) != FVM_OK)
{
    /* Do not install a module requiring v3. */
    return FVM_UNSUPPORTED;
}
/* api.v2.v1: original operations; api.v2: single-lease operations. */
/* At an owner safe point, revoke exactly the registered leases. */
status = api.lease_revoke_many(context, leases, count);
```

The example assumes an existing owner `context`, a borrowed array of `count` registered tokens and a result variable `status`. Query checks exact size, version and core ABI; errors leave the output unchanged. An older host must not silently run an extension requiring v3 with v2. The batch follows [the existing contract](#native-group), including rejection of active callbacks. No code unload follows automatically, and none of these addresses can cross a process or network boundary.

The [C89 negotiation test](../tests/native_lease.c) checks too-short and too-long tables, null output, version/ABI mismatch, surrounding guards and v1/v2 entry identity. The [Linux module](../tests/native_unload/module.c) now consumes only the negotiated v3 table, checks its nested shape and ABI and refuses an absent batch pointer. The [host](../tests/native_unload/host.c) and [workers](../tests/native_unload/workers.c) use that same entry for transactional rollback, revocation and saved-function tests across 32 actual library reloads, 64 active workers and 32 cancellations, including the native JIT. This remains a host-directed trusted module example; a generic loader, ANE/FRE, another OS and independent-machine validation remain open.

<a id="permission-event"></a>
## v0.2868 — AIR PermissionEvent

In admitted AIR SWF44/50/51 code, the [AIR 24 PermissionEvent reference](https://airsdk.dev/reference/actionscript/3.0/flash/events/PermissionEvent.html) defines a final Event subclass in flash.events. It inherits the event system and has one read-only String payload. FlashVM reuses the [native payload table](../src/avm2/payload_events.cpp) and existing dispatcher; the class is not a request for a system permission.

| Member | Contract |
| --- | --- |
| PERMISSION_STATUS | Static immutable String: permissionStatus. |
| PermissionEvent(type, bubbles, cancelable, status) | Type required; defaults false, false, denied. |
| status | Read-only String; retained by clone. |
| clone() | New PermissionEvent with matching flags, type and status, independent dispatch state. |
| toString() | Portable Event formatting with status; exact vendor formatting remains to be compared. |

Example of an explicit synthetic notification (not a platform grant):

```actionscript
import flash.events.EventDispatcher;
import flash.events.PermissionEvent;
import flash.permissions.PermissionStatus;

var dispatcher:EventDispatcher = new EventDispatcher();
dispatcher.addEventListener(PermissionEvent.PERMISSION_STATUS,
    function(event:PermissionEvent):void { trace(event.status); });
dispatcher.dispatchEvent(new PermissionEvent(PermissionEvent.PERMISSION_STATUS,
    false, false, PermissionStatus.DENIED));
```

The [shared caller check](../src/avm2/air_permissions.hpp) admits the class by static QName and reflective lookup only in AIR. Borrowed classes cannot be constructed by a Player caller and their constant is hidden. A borrowed instance still has its base Event state, but status is hidden: membership is false and read/write raise 1069/1056. In AIR the constant and status are non-enumerable and assignment raises 1074. Formatting a borrowed event in a Player caller omits its status. The native hierarchy rejects authored subclasses of the final class.

The [original ABC test](../tests/avm2_air_permissions.cpp) checks direct and dynamic class resolution, default and explicit data, class identity and base type, clone and GC, event dispatch and cancellation by an AIR listener, and cross-domain access. Both execution modes use all three admitted AIR headers and an ordinary SWF43 child. No host permission changes or notifications are generated by creating these events. Automatic platform delivery, PermissionManager, requestPermission, compiler AIR-target catalogue and vendor/physical device validation remain open.

The Linux x86-64 minimal-JIT build with CMake 3.10.3 ran 14 of 16 selected CTest entries successfully, with no failures. Gesture and StageVideo events were skipped in that build; real devices, Windows and Android remain unverified.

<a id="air51-sequences"></a>
## v0.2870 — AIR 51 String, Array and Vector queries

The [String](https://airsdk.dev/reference/actionscript/3.0/String.html), [Array](https://airsdk.dev/reference/actionscript/3.0/Array.html) and [Vector](https://airsdk.dev/reference/actionscript/3.0/Vector.html) AIR 51 references document six new methods:

| Receiver | Member | Result |
| --- | --- | --- |
| String | startsWith(other:String), endsWith(other:String) | Case-sensitive Boolean affix test, including an empty needle. |
| Array, Vector | includes(item:*) | Boolean using ActionScript loose equality (`==`), not strict equality or JavaScript SameValueZero. |
| Array, Vector | isEmpty() | Boolean; the length, not the number of populated slots, must be zero. |

```actionscript
trace("FlashVM".startsWith("Flash")); // true
trace("FlashVM".endsWith("VM"));      // true
trace([1, 2].includes("1"));          // true
trace([].isEmpty());                 // true
var v:Vector.<int> = new <int>[1, 2];
trace(v.includes("2"));              // true
```

[Implementation](../src/avm2/air51_sequences.cpp) shares existing UTF-16 conversion, AVM2 equality, rooted operands and work limits. Counted strings retain embedded zeroes and lone surrogate units. Collection scans use the initial length bound and fetch each element anew; a shortened Vector stops at its current length. There is no mutation by these methods themselves. Argument conversion uses the existing String conversion rules. Wrong argument count raises ArgumentError 1063. Only SWF51 caller domains admit the methods; older callers cannot gain access by borrowing an intrinsic method closure. Array's authored dynamic members remain usable regardless of profile.

[Original ABC test](../tests/avm2_air_sequences.cpp) checks direct/runtime names, arities, method extraction, GC, loose equality and isolated caller profiles. Exact vendor behavior for null String arguments, sparse/mutating collections, prototype access and compiler AIR declarations still needs independent AIR SDK fixtures. This is a partial R53 increment, not a complete AIR 51 library.

Linux x86-64 minimal-JIT, CMake 3.10.3: 15 of 16 selected regressions passed, one skipped, no failures. The new ABC test passed all six SWF44/50/51 and interpreter/JIT combinations without JIT fallback. Independent AIR SDK and other platforms were not tested.

<a id="native-module-loader"></a>
## v0.2872 — Local native C module loader (R55)

The [C89 host interface](../include/flashvm/native_module.h) reuses the negotiated native v3 table and existing per-registration leases. A trusted DSO exports the immutable C-linkage data symbol `flashvm_native_module_v1` with exact descriptor size, format version 1, core ABI, table version 3 and a counted export array. No ANE, ZIP manifest, generated stub or direct link to FlashVM is required. This is a local pointer ABI, never a remote context encoding.

| Host operation | Contract |
| --- | --- |
| [`fvm_native_module_open`](../include/flashvm/native_module.h#L136) | Open an explicitly authorized absolute UTF-8 path. Validate descriptor size/version and core/table ABI before registering anything. |
| [`fvm_native_module_export_count`](../include/flashvm/native_module.h#L148) / [`fvm_native_module_export_name`](../include/flashvm/native_module.h#L149) | Inspect counted names, by index; borrowed metadata is valid during module lifetime only. |
| [`fvm_native_module_register`](../include/flashvm/native_module.h#L165) | Register an export by index with optional rooted capture. Reserve the lease ledger slot before the registration. Each replacement has a separate lease. |
| [`fvm_native_module_close`](../include/flashvm/native_module.h#L196) | Atomically revoke all tracked registrations; only then unload. An active callback prevents the whole close. Saved Functions fail without jumping into module code. If OS close fails, retain the handle for retry, with registrations revoked. |

For a no-link module, callback userdata is a borrowed [`FVM_NativeModuleCallV1`](../include/flashvm/native_module.h#L61) containing the host-owned v3 function table and caller-supplied application userdata. The callback still receives its opaque local `FVM_Context*` in the first argument. See [module source](../tests/native_module/module.c) and [host source](../tests/native_module/host.c), built by CMake 3.10 as independent shared module and linked host. Minimal host sequence (error-handling and context creation omitted):

```c
FVM_NativeModule *module = NULL;
size_t count = 0;
FVM_Result status = fvm_native_module_open(context, absolute_path, app_state, &module);
if (status == FVM_OK) {
    status = fvm_native_module_export_count(module, &count);
    if (status == FVM_OK && count != 0)
        status = fvm_native_module_register(module, 0, NULL);
    /* Host quiesces module work before close, then destroys context. */
    if (fvm_native_module_close(module) == FVM_OK)
        module = NULL;
}
```

This is **host-only** and trusted native code: the OS loader can execute initialization before descriptor validation; neither a descriptor nor opaque pointers sandbox native code. Module-managed threads, non-lease callbacks, foreign contexts and external entry points must be quiesced by the host. In v0.2872 a handle had to be closed before its context; see the revised [v0.2874 contract](#native-module-owner-teardown). Remote session proxies and ANE/FRE adaptation remain open. No guest filesystem path checks or DisVM VFS authority are added or changed. POSIX and Win32 adapters are present; Linux x86-64 tested, Win64/Android/macOS not verified.

[Platform adapter](../src/capi/native_module_platform.cpp) uses local OS loading; [ledger](../src/capi/native_module.cpp) does not duplicate registration/GC. Malformed exports are rejected on inspection or registration. No binary fixture is tracked. The Linux test loads valid and wrong-ABI libraries and a library without the descriptor, checks unchanged outputs, rooted and foreign captures, multiple generations, active-close rollback, actual unloading, saved function invalidation and preservation of an independent replacement. It runs actual AVM1 interpreter/JIT paths; AVM2 acceptance was still open at that checkpoint; see [0.2877](#native-module-avm2).

Linux x86-64 minimal-JIT, CMake 3.10.3: all 10 selected regressions passed, with no failures or skips. New loader: 16 generations, 48 active-close refusals, 16 collected captures; the separate DSO has no unresolved FlashVM imports. Existing v3 fixture: 32 reloads, 64 active workers and 32 cancellations.

<a id="native-module-owner-teardown"></a>
## v0.2874 — Native module owner teardown (R55)

The [public C ABI](../include/flashvm/native_module.h) is unchanged. The owner tracks successfully opened handles in an intrusive doubly linked list without additional allocation. During owner destruction all its services and workers stop first; the library remains loaded throughout object finalization. Just before context deletion, the [internal notification](../src/core/native_module_context.hpp) clears every handle's owner pointer and lease ledger. It neither enters module code nor unloads the library.

- A live owner still uses atomic group revocation before unloading.
- Nested destruction is refused during load/register/unload. Module operations are blocked throughout owner teardown.
- After completed destruction, metadata access and registration return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) with unchanged outputs. Only [`fvm_native_module_close`](../include/flashvm/native_module.h#L196) on the former owner thread is allowed; the host remains responsible for quiescing external entry points and userdata lifetime.
- Multiple contexts can open the same DSO independently. Closing one handle neither revokes another's functions nor unloads the library while the OS retains other references. This is not a remote session or cross-process manager.

The [C89 regression](../tests/native_module/host.c) covers owner-first teardown, removal from the middle of the list, an empty handle, a capture finalizer attempting nested close, unchanged error outputs, execution by the independent owner and actual unloading after the last close on Linux. Context destruction deliberately does not automatically unload native code because the host may have external users of the library. ANE/FRE, independent target-platform testing, remote contexts and G8 remain open.

Linux x86-64 minimal-JIT, CMake 3.10.3: all 10 selected regressions passed, including owner teardown, all AIR SWF44/50/51 interpreter/JIT combinations. The new fixture observed one finalizer and four independent-owner callback entries. Windows/Android/macOS libraries remain untested.

<a id="native-module-avm2"></a>
## v0.2877 — Calling explicitly passed native module functions from AVM2 (R55)

The host may obtain a registered leased function with `fvm_get_global(context, "moduleAdd", &value)` and pass that value explicitly to a guest function. Retain the value according to the existing C API rooting contract across allocations or reentry. This uses the same revocable gate and traced anchor as AVM1; no new public ABI or implicit AS3 native-global lookup is introduced.

| AVM2 operation | Supported locally |
| --- | --- |
| Direct call, fixed or computed `Function.call` and `Function.apply` | Existing native C call receives the same-context arguments and object receiver. Null/undefined use the C API global-receiver convention. Primitive receivers raise TypeError. |
| `typeof`, `is Function`, `length` | Function identity is preserved even after revocation; length is 0 because the C ABI declares no formal arity. |
| Saved call after close | The gate returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49); no unloaded code is called. Active invocation refuses nested module close. |

The bridge verifies the registered gate, resource kind, owner and traced anchor, not arbitrary host function objects. It uses the common [`fvm_function_invoke`](../include/flashvm/function.h#L79) path to retain args, receiver and return values across GC and validates the count and work/depth budget before callback entry. The existing script depth cap is 64; the logical snapshot preflight requires room for count+1 [FVM_Value](../include/flashvm/value.h#L26) slots and an unsigned-int count. These checks do not constrain native library internal allocation. Constructors, additional collection/event/worker callback registrations (the collection subset is addressed in [0.2880](#native-module-collections)), remote proxies, ANE/FRE adaptation and G8 remain open. No sandbox or new permissions are implied.

[Bridge](../src/avm2/native_lease_call.cpp) · [Gate](../src/capi/native_lease.cpp) · [Real dynamic library regression](../tests/native_module/avm2.cpp). Original ABC tests SWF9 and explicit AIR SWF51, interpreter and JIT, embedded NUL data, GC-rooted arguments and unload/revocation. Linux x86-64 minimal-JIT, CMake 3.10.3: 15 selected regressions passed after integration with the newer register JIT, including its nested callee-bound test.

<a id="native-module-collections"></a>
## v0.2880 — Native lease callbacks for Array and Vector (R55)

Explicitly passed owner-local leased functions now work with existing Array
and Vector map, filter, some, every and forEach, and Array.sort's comparator.
The same call gate used by [0.2877](#native-module-avm2) is used for each
invocation, without a new registration path, public ABI or implicit global lookup.
Visits receive (element, index, collection) and the existing thisObject;
Array.sort receives a numeric comparator pair and the source array as receiver
in the current FlashVM implementation. Only existing AVM2 bound methods
apply the special bound-thisObject restrictions. Other unleased C callbacks
remain rejected, and primitive receivers are not admitted by the lease gate.

The existing visitors keep their roots, snapshot/short-circuit rules, work
budget, result construction and typed Vector coercion. Each native entry also
checks lease admission, depth and argument budget. No new limits or collection
semantics are introduced. A saved revoked callback fails on its next attempted
invocation; an empty iteration need not call it. Host external-entry quiescence
remains required before close. Vector.sort, native event/worker callback
registration, remote contexts, ANE/FRE adaptation and G8 are not claimed here.

[Array visits](../src/avm2/array_members.cpp) · [Vector visits](../src/avm2/vector_callbacks.cpp) ·
[Array comparator](../src/avm2/array_sort_keys.cpp) ·
[Original ABC and independent DSO](../tests/native_module/avm2.cpp).
The test checks map output, typed Vector results, original elements selected by
filter, exact short-circuit counts, forEach, numeric sort, rejected unleased
and primitive-receiver calls, active-close refusal per entry and rejection
after module unload.

The module regression ran SWF9, SWF10 and explicit AIR SWF51, each in interpreter and actual JIT: 168 callback entries and 168 active-close refusals across six runs.

Linux x86-64 minimal-JIT, CMake 3.10.3: all 12 selected regressions passed, including original guest closures, collection visitors, AIR sequences, register JIT containers and native module lifecycle.

<a id="native-module-events"></a>
## v0.2882 — AVM2 event delivery to native lease Functions (R55)

Explicitly passed owner-local leased Functions now work as strong and weak
EventDispatcher listeners. Both ABC and outside-script delivery use the shared
gate, execution budget, argument snapshot and AVM2 reentry guard; a lease has
no ABC domain to resolve. Lease identity is exact Function identity rather
than mutable object indices; weak registration observes the Function itself,
preserving existing ABC method rules.

Attempting delivery to a saved revoked listener returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49)
(the existing error-stop dispatch rule); removal by the same Function remains
possible without entering the module. A weak subscription does not retain
a revoked Function without other roots. ABI and numeric limits are unchanged.

[Delivery](../src/avm2/callback_delivery.cpp) ·
[Weak references](../src/avm2/weak_listener.cpp) ·
[DSO regression](../tests/native_module/event_callbacks.cpp).
Original ABC checks duplicate subscription, removal, external/internal dispatch,
weak subscription/GC and active-close refusal, then absence of DSO entry after
real unload. SWF9, SWF10 and AIR SWF51, interpreter and JIT: three additional
module entries and three active-close refusals in each mode.
G8, remote execution and ANE/FRE remain open.


Linux x86-64, CMake 3.10.3: 9 selected regressions passed, 2 skipped
(no Flex mxmlc for independent gesture and StageVideo movies).

<a id="native-module-timers"></a>
## v0.2883 — AS3 timers with native lease Functions (R55)

The existing owner queue and argument snapshot now explicitly identify a
same-context lease scheduled through flash.utils setTimeout/setInterval.
Delivery uses the [common AVM2 entry](#native-module-events), including its
budget and reentry guard. clearTimeout/clearInterval recognize such records
without cancelling a legacy AVM1 timer for the same Function. The shared
registration ID and scheduler limits are unchanged.

When a lease is revoked, its next-delay hint becomes zero and the next
owner poll cancels its scheduled calls even before their original deadlines.
Cancellation charges ordinary queue work and does not increase the delivered
count. NOT_FOUND returned by a live callback still propagates. Legacy AVM1
timers and Async.post keep their existing behavior; no C ABI change.

[AS3 utilities](../src/avm2/timer_utility.cpp) ·
[Poll](../src/standard/timer_poll.cpp) ·
[Regression](../tests/native_module/timer_callbacks.cpp).
Original ABC calls the bound flash.utils utilities directly and with
Function.apply. Checks include one-shot and periodic deliveries, both clear
utilities, GC, AVM1 isolation, a live callback error and cleanup of two
long-delay registrations after real DSO unload. SWF9, SWF10 and AIR SWF51,
interpreter and actual JIT: 198 DSO entries and 198 active-close refusals
across six runs of the complete regression fixture. Linux x86-64, CMake
3.10.3: all 16 selected regressions passed, including timer budgets, GC,
worker cancellation and register-JIT checkpoints. G8 remains open.

<a id="native-module-replace"></a>
## v0.2885 — Native lease callbacks for String.replace (R55)

Explicitly passed owner-local leased Functions are now recognized as
replacement callbacks in both literal and RegExp matches. The existing
String.replace PCRE2-16 path and shared AVM2 lease gate are used, with no
new registration mechanism or ABI. Ordinary replacement templates and
ABC callbacks retain their behavior. The callback receives the match,
captures (undefined for nonparticipating groups), UTF-16 offset and input.
Its result is coerced to String and inserted as counted literal data,
not as replacement template tokens.

A saved revoked callback returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) on a matching attempt
without entering the DSO. A missing match does not invoke the callback
and preserves the input. Existing result, memory and work limits remain.
[Replacement](../src/avm2/regexp_replace.cpp) ·
[Regression](../tests/native_module/text_callbacks.cpp).
Original ABC checks literal/global RegExp replacement, two ordered offsets,
nonparticipating capture, NUL-containing result, GC, active-close refusal,
revocation and non-matching input after unload. SWF9, SWF10 and AIR SWF51,
interpreter and actual JIT: 216 DSO entries and 216 active-close refusals
across six runs of the complete regression fixture. Linux x86-64,
CMake 3.10.3: 12 regressions passed, 1 (String/Vector source-built SWF)
skipped without Flex SDK. Remote contexts, ANE/FRE and G8 remain open.

<a id="native-private"></a>
## v0.2889 — Private Functions from local and DisVM modules (R55)

[fvm_native_lease_create](FVM_NATIVE_LEASE_CREATE.md) · [fvm_native_module_function](FVM_NATIVE_MODULE_FUNCTION.md) · [fvm_styxrpc_module_lease](FVM_STYXRPC_MODULE_LEASE.md) · [fvm_styxrpc_module_unload](FVM_STYXRPC_MODULE_UNLOAD.md)

A host can pass a Function directly into AVM2 without publishing an AS global.
Choose a host callback, an export of an already opened library or a checked
StyxRPC proxy. Keep the Function rooted across collections. The local loader
tracks its own registrations. For DisVM the host can revoke one token or retire
all bindings of one proxy using the existing unload path. The borrowed transport
must outlive outstanding users. No host pointer crosses the connection.

The [guest](../tests/styxrpc/module-lease.cpp) calls next(41), observes 42,
handles a remote exception on zero and uses apply for a real/string tuple.
It checks independent bindings, collection, property replacement and stale calls.
The [driver](../../lib/styxrpc/tests/flashvm/run.py) runs a separate DisVM.
With the paired SDK configured, run ctest -R 'module-load|flashvm-library|object-image'
in its StyxRPC build. Linux x64 passed with SWF9 and AIR51, interpreter and
native JIT, over local sockets and TCP loopback. These runs do not establish
two-machine behavior, ANE/FRE support or G8 completion.

<a id="lease-button"></a>
## v0.2895 — Tutorial button with two interchangeable handlers (R55)

[One AS3 button with interchangeable C and DisVM handlers](../examples/embedding/lease_button/README.md) — real AS3 source compiled with the native compiler.
One Sprite receives a private Function from the C module, then one from the checked DisVM proxy.
Mouse-event delivery produces 141, then 42; a disconnected click preserves 42.
Unloaded providers leave rooted saved Functions returning [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) through the C ABI.
Paired CTest covers UNIX and TCP loopback with interpreter and native JIT, headless and on one machine.
The tutorial does not close G8, ANE/FRE or hardware platform acceptance.

**0.2896:** [Lesson in Help → Tutorials → External functions](../../ide/tutorials/external-functions.md) uses its own [Limbo module](../examples/embedding/lease_button/LeaseButtonProvider.b). The paired test compiles it, exposes only next, verifies the remote zero error, recovery and result 42. Both the project Limbo compiler and bootstrap were exercised. The installed help catalog verifies both locales and exact source payloads. This is not physical IDE UI acceptance.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ABI_VERSION` | macro / define | [include/flashvm/flashvm.h:25](../include/flashvm/flashvm.h#L25) |
| `FVM_AIR_33_1` | enum constant | [include/flashvm/air.h:19](../include/flashvm/air.h#L19) |
| `FVM_AIR_50` | enum constant | [include/flashvm/air.h:20](../include/flashvm/air.h#L20) |
| `FVM_AIR_51` | enum constant | [include/flashvm/air.h:21](../include/flashvm/air.h#L21) |
| `fvm_air_inspect` | function | [include/flashvm/air.h:33](../include/flashvm/air.h#L33) |
| `fvm_air_load_memory` | function | [include/flashvm/air.h:45](../include/flashvm/air.h#L45) |
| `FVM_AIRProfile` | enum | [include/flashvm/air.h:17](../include/flashvm/air.h#L17) |
| `fvm_avm1_set_camera_source` | function | [include/flashvm/avm1_camera.h:34](../include/flashvm/avm1_camera.h#L34) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:208](../include/flashvm/fre.h#L208) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:217](../include/flashvm/fre.h#L217) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `fvm_get_global` | function | [include/flashvm/value.h:125](../include/flashvm/value.h#L125) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_advance` | function | [include/flashvm/movieclip.h:167](../include/flashvm/movieclip.h#L167) |
| `fvm_native_api_query_v2` | function | [include/flashvm/native_lease.h:81](../include/flashvm/native_lease.h#L81) |
| `fvm_native_api_query_v3` | function | [include/flashvm/native_lease.h:106](../include/flashvm/native_lease.h#L106) |
| `FVM_NATIVE_API_VERSION_2` | macro / define | [include/flashvm/native_lease.h:13](../include/flashvm/native_lease.h#L13) |
| `FVM_NATIVE_API_VERSION_3` | macro / define | [include/flashvm/native_lease.h:84](../include/flashvm/native_lease.h#L84) |
| `fvm_native_lease_create` | function | [include/flashvm/native_lease.h:38](../include/flashvm/native_lease.h#L38) |
| `fvm_native_lease_register` | function | [include/flashvm/native_lease.h:26](../include/flashvm/native_lease.h#L26) |
| `fvm_native_lease_revoke` | function | [include/flashvm/native_lease.h:48](../include/flashvm/native_lease.h#L48) |
| `fvm_native_lease_revoke_many` | function | [include/flashvm/native_lease.h:61](../include/flashvm/native_lease.h#L61) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:196](../include/flashvm/native_module.h#L196) |
| `fvm_native_module_export_count` | function | [include/flashvm/native_module.h:148](../include/flashvm/native_module.h#L148) |
| `fvm_native_module_export_name` | function | [include/flashvm/native_module.h:149](../include/flashvm/native_module.h#L149) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../include/flashvm/native_module.h#L175) |
| `fvm_native_module_open` | function | [include/flashvm/native_module.h:136](../include/flashvm/native_module.h#L136) |
| `fvm_native_module_register` | function | [include/flashvm/native_module.h:165](../include/flashvm/native_module.h#L165) |
| `FVM_NativeApiV2` | struct | [include/flashvm/native_lease.h:66](../include/flashvm/native_lease.h#L66) |
| `FVM_NativeApiV3` | struct | [include/flashvm/native_lease.h:89](../include/flashvm/native_lease.h#L89) |
| `FVM_NativeFunction` | callback typedef | [include/flashvm/value.h:41](../include/flashvm/value.h#L41) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:20](../src/capi/native_module.cpp#L20) |
| `FVM_NativeModuleCallV1` | struct | [include/flashvm/native_module.h:61](../include/flashvm/native_module.h#L61) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../include/flashvm/standard.h#L23) |
| `fvm_styxrpc_module_lease` | function | [include/flashvm/styxrpc_module.h:90](../include/flashvm/styxrpc_module.h#L90) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../include/flashvm/styxrpc_module.h#L100) |
| `FVM_SWF_DEFAULT_LIMIT` | macro / define | [include/flashvm/swf.h:15](../include/flashvm/swf.h#L15) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `FVM_SWFInfo` | struct | [include/flashvm/swf.h:19](../include/flashvm/swf.h#L19) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
