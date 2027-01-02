# Passing an FRE function to FlashVM

**0.3189 · FRE status.** [Native wake registration](FVM_FRE_EXTENSION_STATUS_NOTIFY.md) and [aggregate queue count](FVM_FRE_EXTENSION_STATUS_PENDING.md) support event-driven embedding without changing the AIR ABI.

**0.3136 · [FRENewObject](FRENEWOBJECT.md).** An AIR callback can construct a public Object subclass already initialized in the calling movie.

**0.3135 · [FRE](FRECALLOBJECTMETHOD.md).** Public AS3 methods, slots and accessors on local Object subclasses share the AIR execution budget.

**0.3130 · FRE.** [AVM2 errors](FREGETOBJECTPROPERTY.md) expose three read-only fields to native code. Script subclasses and remote handles are outside this profile.

**0.3129 · FRE.** A synchronous [AIR callback](FRECALLOBJECTMETHOD.md) requires an own ABC closure on a plain Object. General prototype dispatch and remote handles remain open.

**0.3128.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#vector) supports slice and concat for typed vectors plus push, unshift, pop, shift and reverse for numeric elements.

**0.3127.** [FRENewObject](FRENEWOBJECT.md#vector) creates typed vectors. Read and write length and fixed through properties. When fixed is true, the length is protected and existing elements remain writable.

**0.3126.** [Matrix3D](FRECALLOBJECTMETHOD.md#matrix3d) reports FRE_TYPE_OBJECT. position returns an independent Vector3D and rawData a copy of 16 column-major coefficients in a Vector.&lt;Number&gt;. Assign a changed copy back to update the matrix. A null rawData or another length leaves it unchanged. determinant is read-only.

**0.3122.** [Vector3D](FRECALLOBJECTMETHOD.md#vector3d) reports FRE_TYPE_OBJECT. Extensions can write finite Numbers to x, y, z and w. The length and lengthSquared properties are read-only.

**0.3121 · Date.** [FRENewObject](FRENEWOBJECT.md) creates native dates. AMF0 and AMF3 dates support the same numeric operations through [FRECallObjectMethod](FRECALLOBJECTMETHOD.md#date).

**0.3119.** Read and write [AMF0 records](FRECALLOBJECTMETHOD.md#amf0-data) in a private local ByteArray with objectEncoding 0.

**0.3115 · Plain Object.** [FRESetObjectProperty](FRESETOBJECTPROPERTY.md) can create own fields on an Object constructed by FRENewObject during this callback. Previously existing writable data remains replaceable on input objects.

**0.3114 · ByteArray.** [FRECallObjectMethod](FRECALLOBJECTMETHOD.md) supports readObject() and writeObject(value) on a private complete ByteArray with objectEncoding 3. No ActionScript serialization callbacks are invoked. Failed calls leave both cursor and data unchanged.

**0.3113 · AIR 50/51.** [ExtensionContext.getExtensionInfo and ExtensionInfo.load](AIR_EXTENSION_INFO.md) expose registration status, descriptor text and on-demand activation. For translations the first nonempty XML entry in document order wins.

**0.3112 · ExtensionContext.call.** On an AS3-created instance, an unknown function name or a malformed key, including an embedded zero, raises ArgumentError. A call after dispose raises Error, as does an invalid native result token. These exceptions have errorID 0. The private marker belongs to the function, so a saved reference follows the same rule after collection and even when invoked with a different receiver. No pointer to a disposed context is retained. The [AVM2 adapter](../src/avm2/native_lease_call.cpp) passes through allocation errors, unsupported data and execution limits. Host-created proxies and calls through [fvm_function_invoke](../include/flashvm/function.h#L79) retain the C contract. [Regression](../tests/fre_air.cpp) covers SWF 44, 50 and 51 in both modes.

**0.3111 · AIR 50/51.** For activation via `ExtensionContext.loadExtension(id, null)` the host can register a [verified ANE](FVM_FRE_EXTENSION_DEFER_ANE.md) or [FRE callbacks](FVM_FRE_EXTENSION_DEFER.md) ahead of time. Before activation createExtensionContext returns null and [fvm_fre_context_create](../include/flashvm/fre.h#L101) returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49).

**0.3107 · StatusEvent.** Each successful unpaused [fvm_advance](FVM_ADVANCE.md) with an active AIR root, even with zero elapsed time, delivers at most one queued status to an AS3-created ExtensionContext after normal playback work. The [dispatcher](../src/capi/fre_dispatch.cpp) rotates extensions and instances before entering a listener. Each instance retains FIFO order. No listener runs under the registry lock. The listener may call dispose, which drops all remaining messages on that instance. Listener errors propagate with the event consumed. Explicitly created host contexts still use [manual dispatch](FVM_FRE_CONTEXT_DISPATCH_STATUS.md). A direct movie clip step does not poll. [Regression](../tests/fre_air.cpp) covers pause, reentry, exceptions, self-disposal and three simultaneous queues.

The [AIR factory](FVM_FRE_EXTENSION_PUBLISH.md) limits one registration to a copied ID of 1 through 1024 bytes and a positive host-selected count of live AS3 instances. At capacity creation returns null without entering the initializer. [Tests](../tests/fre_air.cpp) exercise rejection, release and slot reuse.

**0.3104 · Shared data.** On a [host-issued object](FVM_FRE_CONTEXT_OBJECT.md) use `ctx.actionScriptData = value` or `ctx["actionScriptData"]`. The [native getter](FREGETCONTEXTACTIONSCRIPTDATA.md) and [setter](FRESETCONTEXTACTIONSCRIPTDATA.md) see the same slot. It starts as null and stays separate from native data and other contexts. Assignment accepts null, Boolean, Number, valid counted UTF-8 strings and supported local FRE objects. The adapter pins objects by identity, copies strings including embedded zero bytes and validates the replacement before releasing the old value. An unsupported value or exhausted FRE budget leaves the slot unchanged. Retained guest references lose access on disposal.

**0.3100 · Export lifetime.** The host may pass a [dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md) or an individual [named Function](FVM_FRE_CONTEXT_FUNCTION.md) through the existing [live function broker](REMOTE_FUNCTIONS.md). Transfer only the required authority. The dispatcher can reach the entire table. The callback runs on the broker thread with the original heap. FRE tokens and host pointers stay there. Reclaim the heap with `fvm_context_function_serve(owner, 0)` before reading status events or [disposing the context](FVM_FRE_CONTEXT_DISPOSE.md). Disposal removes the broker roots for that context. Calls to its stale proxies return [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) while the authority remains available. Closing the broker can instead cause a transport failure.

[fvm_fre_context_object](FVM_FRE_CONTEXT_OBJECT.md) · [fvm_fre_context_dispatcher](FVM_FRE_CONTEXT_DISPATCHER.md)

[fvm_fre_extension_open_ane](FVM_FRE_EXTENSION_OPEN_ANE.md) binds the verified ANE library pair to host callbacks.

[Local geometry calls](FRECALLOBJECTMETHOD.md) accept Point and Rectangle tokens. A returned object stays rooted until the callback exits.

[ColorTransform](FRENEWOBJECT.md) supports [reads](FREGETOBJECTPROPERTY.md), [writes](FRESETOBJECTPROPERTY.md), [concat and bitmap application](FRECALLOBJECTMETHOD.md). The adapter checks native identities in the active local callback.

**0.3029 · R55.** [Masked BitmapData bounds through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getColorBoundsRect method returns an independent Rectangle.

**0.3024 · R55.** [BitmapData and ByteArray pixel exchange through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The getPixels and setPixels methods share the AVM2 ARGB conversion.

**0.3023 · R55.** [BitmapData channels through FRE](FRECALLOBJECTMETHOD.md#bitmapdata). The copyChannel and merge methods share allocation-free pixel traversal with ActionScript.

**0.3017 · R55.** [Point and Rectangle](FRENEWOBJECT.md) for [fillRect and copyPixels](FRECALLOBJECTMETHOD.md#bitmapdata) with clipping, alpha masks and overlap.

**0.3009 · R55.** [BitmapData operations from FRE extensions](FRECALLOBJECTMETHOD.md#bitmapdata). Added clone, scroll and floodFill. Arbitrary guest methods remain open.

**0.3005 · R55.** [FRE pixel access for BitmapData](FRECALLOBJECTMETHOD.md). Four methods and three read-only properties. General guest and remote calls remain open.

[Русский](FRE_ADAPTER.ru.md) · [AIR runtime](AIR_RUNTIME.md#fre) · [C API](API_INDEX.md) · [R55 tasks](AIR_COMPATIBILITY_ROADMAP.md)

The host knows the address of a trusted extension initializer. It asks for a table of names, obtains a revocable Function and passes it to ActionScript. For example, two windows can use the same function with separate counters. Closing the first context revokes only the functions of the first window.

[Reading an ANE](FVM_ANE_READ_LIBRARY.md) locates files inside an archive without executing code. This adapter binds sources built together using [fre.h](../include/flashvm/fre.h) and [fre_values.h](../include/flashvm/fre_values.h). It requires trusted native code running in the same process. A fault in that code can stop the process.

## Run the C89 counter

From the repository root on Linux with CMake 3.10, C and C++ compilers and Make, run the following commands. The example runs without a separate AIR SDK.

```sh
ROOT="$PWD"
mkdir -p ../fre-lab
cd ../fre-lab
cmake -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF "$ROOT/flashVM"
cmake --build . --target flashvm_tests_fre_example
./flashvm_tests_fre_example
```

The [source](../tests/fre_example.c) includes both the extension and the caller. Start with count_args. It takes the argument count argc and returns it as a Number. Follow the calls inside run_counter.

1. [fvm_fre_extension_open](FVM_FRE_EXTENSION_OPEN.md) calls initialize once and receives counter_init. The host keeps the code and data live through extension close.
2. [fvm_fre_context_create](FVM_FRE_CONTEXT_CREATE.md) calls counter_init. The adapter copies the name count. Each function can have a separate functionData pointer. All functions of one instance can also share a pointer written with [FRESetContextNativeData](FRESETCONTEXTNATIVEDATA.md) and read with [FREGetContextNativeData](FREGETCONTEXTNATIVEDATA.md).
3. [fvm_fre_context_function](FVM_FRE_CONTEXT_FUNCTION.md) finds count by its five bytes. Add a separate pin to use it after revocation. The two numeric arguments produce `count(10, 20) = 2`.
4. [fvm_fre_context_dispose](FVM_FRE_CONTEXT_DISPOSE.md) revokes all functions of the instance before its finalizer runs. After collection the saved function returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). The host releases its own pin.
5. [fvm_fre_extension_close](FVM_FRE_EXTENSION_CLOSE.md) releases the extension after the last instance. On success the example prints `Revoked count returned FVM_NOT_FOUND.`. On failure it reports the operation and exits with a nonzero status.

## Values and bounds

Inspect the type with [FREGetObjectType](FREGETOBJECTTYPE.md). NULL represents ActionScript null. Other tokens last until the current callback returns. Even when the value stays the same, an old token is invalid in another call.

| Type | Read | Create |
| --- | --- | --- |
| Number | [FREGetObjectAsDouble](FREGETOBJECTASDOUBLE.md) | [FRENewObjectFromDouble](FRENEWOBJECTFROMDOUBLE.md) |
| Boolean | [FREGetObjectAsBool](FREGETOBJECTASBOOL.md) | [FRENewObjectFromBool](FRENEWOBJECTFROMBOOL.md) |
| String | [FREGetObjectAsUTF8](FREGETOBJECTASUTF8.md) | [FRENewObjectFromUTF8](FRENEWOBJECTFROMUTF8.md) |
| ByteArray | [FREAcquireByteArray](FREACQUIREBYTEARRAY.md) | Supply from AVM2 |
| BitmapData | [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.md) | Supply from AVM2 |
| Array / Vector | [FREGetArrayLength](FREGETARRAYLENGTH.md), [FREGetArrayElementAt](FREGETARRAYELEMENTAT.md) | Supply from AVM2 |
| Object | [FREGetObjectProperty](FREGETOBJECTPROPERTY.md), [FRESetObjectProperty](FRESETOBJECTPROPERTY.md) | Supply from AVM2 |

FRE string lengths in bytes **include** the terminating zero. Embedded zero bytes survive. Double, Bool and UTF-8 require an exact type match. Objects other than supported ordinary Object, Point, Rectangle, ColorTransform, Array, Vector, ByteArray and BitmapData, undefined and unpaired surrogates in the arguments give [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) before the callback runs.

A [context](../src/capi/fre_context.cpp) accepts up to 4096 unique functions and up to 1024 UTF-8 bytes per name or type excluding the terminator. The [value store](../src/capi/fre_values.cpp) limits each invocation to 64 MiB or a smaller nonzero memory_limit_bytes. It counts the argc × sizeof(FREObject) array, sizeof([FVM_Value](../include/flashvm/value.h#L26)) per non-null token and copied strings including the terminator. This is a payload limit excluding container overhead. One nonrecycling counter supplies context and value tokens through UINTPTR_MAX.

Function and data operations run synchronously on the owner thread. Other threads may post events. Reentering a callback or closing an active instance is rejected. VM destruction detaches the host records. The host still disposes instances and closes the extension in order. A throwing finalizer consumes its record, so do not retry.

The [AVM2 test](../tests/fre_context.cpp) passes a Function into ABC for SWF 9 and AIR SWF 51. [Table tests](../tests/fre_tables.cpp) and [budget tests](../tests/fre_budget.cpp) cover failure paths. ExtensionContext binding, arbitrary objects, authored Array subclasses and loading arbitrary binary extensions remain open. Compare the [AIR context model](https://docs.ruffle.rs/en_US/air/extensions/WSb464b1207c184b14-2c95362d12937e5c13e-7fff.html).

<a id="script-data"></a>
## R55 · Retain ActionScript values across FRE calls

[FRESetContextActionScriptData](FRESETCONTEXTACTIONSCRIPTDATA.md) · [FREGetContextActionScriptData](FREGETCONTEXTACTIONSCRIPTDATA.md)

Since v0.2972 a context keeps a private primitive copy or a separate GC pin for an admitted local Object, Point, Rectangle, ColorTransform, Array, Vector, ByteArray or BitmapData. Each callback receives a fresh token; object reads gain another frame root. Objects retain identity, not a deep copy. The initial value is null and NULL clears it. VM destruction clears object slots before a detached finalizer; primitives remain available. The native pointer is independent. Never retain the FREObject itself. Saving an object costs sizeof([FVM_Value](../include/flashvm/value.h#L26)), reading one costs two sizeof([FVM_Value](../include/flashvm/value.h#L26)); copied strings include their terminators. Initializer and finalizer budgets are separate. Failure preserves the previous slot. [Object regression](../tests/fre_properties.cpp) covers two independent pins, budget refusal, explicit GC and detach.

[UTF-8, GC, rollback](../tests/fre_script_data.cpp) · [API](../src/capi/fre_script_data.cpp).

<a id="status"></a>
## R55 · Asynchronous FRE events for AVM2

[FREDispatchStatusEventAsync](FREDISPATCHSTATUSEVENTASYNC.md) · [fvm_fre_context_poll_status](FVM_FRE_CONTEXT_POLL_STATUS.md) · [fvm_fre_context_dispatch_status](FVM_FRE_CONTEXT_DISPATCH_STATUS.md)

An extension thread posts two UTF-8 strings using a token. The owner reads an event in C or delivers it as an AVM2 StatusEvent. The host chooses the dispatcher for manual contexts. The AIR loop delivers messages on AS3-created instances. From the initializer, share only the FREContext token with a worker, using the application’s normal synchronization. Post job.done at level info. On a host update choose one way to receive the event. Calling poll consumes a record, so dispatch would receive the next one. Shutdown drops pending records. Join workers before unloading native code.

[FIFO](../tests/fre_status.cpp) · [AVM2](../tests/fre_status_avm2.cpp).

<a id="integers"></a>
## R55 · Exact 32-bit integers in FRE

[FREGetObjectAsInt32](FREGETOBJECTASINT32.md) · [FRENewObjectFromInt32](FRENEWOBJECTFROMINT32.md) · [FREGetObjectAsUint32](FREGETOBJECTASUINT32.md) · [FRENewObjectFromUint32](FRENEWOBJECTFROMUINT32.md)

FlashVM stores integers as Number and preserves all 32 bits. Reads also accept Boolean as 0 or 1. A fraction, NaN, infinity or an out-of-range value is rejected without changing the result.

[C++](../src/capi/fre_integers.cpp) · [int32_t, uint32_t](../tests/fre_integers.cpp) · [AVM2](../tests/fre_context.cpp).

<a id="byte-array"></a>
## R55 · Editing a ByteArray from C

Pass a local ByteArray to the [extension function](FVM_FRE_CONTEXT_FUNCTION.md).
For example, to replace the first byte of a packet, read the other arguments
first. Call [FREAcquireByteArray](FREACQUIREBYTEARRAY.md), check the length,
edit the copy and call [FREReleaseByteArray](FRERELEASEBYTEARRAY.md) with
the same token. Return the token to give AVM2 the original object with
the edited bytes and its position unchanged. ByteArrays cannot be saved
as [context data](FRESETCONTEXTACTIONSCRIPTDATA.md).

The full array length counts against the remaining call budget until
release. All other FRE operations on this thread, including posting status,
return `FRE_ILLEGAL_STATE` while the view is live. A separate thread can
still post status. Private stream buffers and shared Worker storage are
excluded. Exiting without release fails the call and discards the pending
copy.

Build the [AIR SWF 51 test](../tests/fre_byte_array.cpp) in the build
directory from the example above. It checks the budget boundary, interpreter
and JIT when available.

```sh
cmake --build . --target flashvm_tests_fre_byte_array
./flashvm_tests_fre_byte_array
```

<a name="bitmap"></a>

## R55 · Editing a BitmapData from C

[FREAcquireBitmapData](FREACQUIREBITMAPDATA.md) · [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.md) · [FREInvalidateBitmapDataRect](FREINVALIDATEBITMAPDATARECT.md) · [FREReleaseBitmapData](FRERELEASEBITMAPDATA.md)

One active ByteArray or BitmapData view at a time. Straight ARGB32 in a separate buffer; rectangle marks form an exact union, with writeback only on release. Temporary cost 4N + ceil(N/8) bytes for N pixels within the shared callback budget. An unclosed view discards edits. The context slot also accepts released BitmapData and ByteArray via the separate object pin. [Tutorial](../../ide/tutorials/fre-c-bitmap.md).

Regression: [flashvm_tests_fre_bitmap_data](../tests/fre_bitmap_data.cpp).

<a name="collections"></a>

## R55 · Collections from C

[FREGetArrayLength](FREGETARRAYLENGTH.md) · [FREGetArrayElementAt](FREGETARRAYELEMENTAT.md) · [FRESetArrayLength](FRESETARRAYLENGTH.md) · [FRESetArrayElementAt](FRESETARRAYELEMENTAT.md)

Ordinary local Array admits sparse indices through 0xfffffffe and logical length through 0xffffffff; Vector uses dense typed cells and honors fixed length. A hole returns an invalid non-null token, AS null a null token. Reading an object retains it until callback exit for one additional sizeof([FVM_Value](../include/flashvm/value.h#L26)). Writes apply immediately; strings are copied into VM storage. Script getters, authored Array subclasses, arbitrary objects and remote tokens are outside this adapter. [Tutorial](../../ide/tutorials/fre-c-array.md). [Regression](../tests/fre_collections.cpp).

<a id="properties"></a>
## v0.2966 — Ordinary Object properties

[FREGetObjectProperty](FREGETOBJECTPROPERTY.md) · [FRESetObjectProperty](FRESETOBJECTPROPERTY.md)

An owner-local ordinary Object with the original built-in Object prototype, no callable or opaque resource, reports FRE_TYPE_OBJECT. Read and replace existing own public data, including numeric keys. Names use valid NUL-terminated UTF-8, at most 1024 bytes excluding the NUL; leading control characters and __proto__ are excluded. Adding fields is limited to plain objects created by FRENewObject during this callback. Accessor/watcher descriptors, alternate numeric representations and unsupported flags return FRE_ILLEGAL_STATE; readonly writes return FRE_READ_ONLY. No getters, setters, script exceptions or coercion run. Existing undefined returns a never-valid non-null token, null returns zero. Extracted objects gain a distinct GC root; writes use the common GC barrier, and strings are copied into VM storage within the shared budget. General named class construction beyond the [trusted subset](FRENEWOBJECT.md), full prototype resolution, method invocation, arbitrary objects/classes and foreign SDK ABI loading remain open. [Tests](../tests/fre_properties.cpp): AIR SWF51, interpreter/JIT, two budget boundaries and collection after detachment.

## v0.2987 — Construct and fill ByteArray

[FRENewObject](FRENEWOBJECT.md) creates a local ByteArray; [FRESetObjectProperty](FRESETOBJECTPROPERTY.md) changes length, position, objectEncoding and endian; [FREGetObjectProperty](FREGETOBJECTPROPERTY.md) also reads bytesAvailable. After resizing, use the existing FREAcquireByteArray/FREReleaseByteArray. No shared-memory access, guest execution or arbitrary class construction.

[FRECallObjectMethod](FRECALLOBJECTMETHOD.md) dispatches 22 built-in methods on local ByteArrays for numbers, Booleans, UTF-8 and range transfers without guest execution. General method dispatch, guest exceptions and remote tokens remain open.

## v0.2989 — Construct BitmapData

[FRENewObject](FRENEWOBJECT.md) creates a bounded solid BitmapData with exact width, height, transparency and ARGB primitives. Uses the existing native RGBA storage and [FREAcquireBitmapData2](FREACQUIREBITMAPDATA2.md) for edits, without guest property dispatch. Pixels survive callback return when the result is returned to its caller.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_context_function_serve` | function | [include/flashvm/capability.h:80](../include/flashvm/capability.h#L80) |
| `fvm_fre_context_create` | function | [include/flashvm/fre.h:101](../include/flashvm/fre.h#L101) |
| `fvm_fre_context_dispatch_status` | function | [include/flashvm/fre.h:219](../include/flashvm/fre.h#L219) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:228](../include/flashvm/fre.h#L228) |
| `fvm_fre_context_dispose` | function | [include/flashvm/fre.h:121](../include/flashvm/fre.h#L121) |
| `fvm_fre_context_function` | function | [include/flashvm/fre.h:111](../include/flashvm/fre.h#L111) |
| `fvm_fre_context_object` | function | [include/flashvm/fre.h:237](../include/flashvm/fre.h#L237) |
| `fvm_fre_context_poll_status` | function | [include/flashvm/fre.h:210](../include/flashvm/fre.h#L210) |
| `fvm_fre_extension_close` | function | [include/flashvm/fre.h:128](../include/flashvm/fre.h#L128) |
| `fvm_fre_extension_open` | function | [include/flashvm/fre.h:63](../include/flashvm/fre.h#L63) |
| `fvm_fre_extension_open_ane` | function | [include/flashvm/fre.h:93](../include/flashvm/fre.h#L93) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
