# Load SWF and images from AS3

[Русский](AVM2_SWF_LOADER.ru.md) · [AVM2 roadmap](AVM2_ROADMAP.md#2-abc-and-swf-loading-within-a-session)

In FlashVM v0.2066, a `Loader` is a native display container that can hold
one loaded object. FlashVM v0.2125 accepts PNG, JPEG and single-frame GIF
through the same VFS route and publishes a Bitmap with BitmapData. The
image build must include the corresponding native codec. Add the container with
`addChild`, register listeners on `contentLoaderInfo`, and pass a
`URLRequest` to `load`. The loader inherits the native display transforms
of its ancestors. Each loaded AS3 movie starts with its own dictionary,
ABC domain and instance state. [Native display binding](../src/avm2/loader_values.cpp)

## Requests and content

| API | Supported behavior |
| --- | --- |
| `new Loader()` | Creates an empty display container and one stable `LoaderInfo`. Loading can start while the container is off stage. |
| `new URLRequest(url)` | Stores a string URL. The optional argument defaults to null. Assign `request.url` before using a request constructed without a URL. |
| `load(request, context = null)` | Copies the request URL and selected application domain into a queued operation and returns void. A newer operation on the same Loader supersedes a pending one. |
| `loadBytes(bytes, context = null)` | Queues a private copy of the complete ByteArray and the selected application domain, preserving the buffer's position. An empty buffer raises ArgumentError. |
| `close()` | Cancels a pending load and returns void. It keeps existing content if the replacement has yet to run. Call it from `OPEN` to cancel before reading, or from `PROGRESS` to stop the pending request. |
| `unload()` | Queues removal and returns void. It supersedes any pending load. The content is detached at the owner's next opportunity to handle the operation. |
| `content`, `contentLoaderInfo` | Read the loaded display object or null, and the stable LoaderInfo. A loaded root's `loaderInfo` points to the same dispatcher while loaded. |
| `LoaderInfo.content`, `loader`, `url`, `bytesLoaded`, `bytesTotal` | Read the current display object, its Loader, the requested or resolved path, and the byte counts. A stream publishes received bytes and its announced total. A complete VFS buffer gives both counters its size. |
| [`LoaderInfo.bytes`](../src/avm2/loader_bytes.inc) | Returns a new ByteArray at position 0. The main movie exposes FWS. Children expose original SWF or image bytes without a second VFS read. Returns null before installation and after unload. A foreign origin raises SecurityError #2122. Retained input counts against the loader budget until release. |
| `LoaderInfo.loaderURL` | Source of the SWF that started the active load, available to `OPEN` listeners. The main SWF reports its own source. A source may be absent in an in-memory host. |
| `LoaderInfo.contentType` | Media type of the loaded object, or null until publication and after unload. |
| `LoaderInfo.applicationDomain` | Domain of the loaded ABC plan, or null when the load has no AS3 content. It returns the supplied domain object for an explicit selection. |

Property and call dispatch runs through the same AVM2 handlers in the
interpreter and JIT. `addChild` accepts a detached native clip. Loaded
content uses the Loader's own load and unload operations.
[Request handling](../src/avm2/loader.cpp) · [Display bindings](../src/avm2/display.cpp)

### Restricting AVM1 loads

`Security.disableAVM1Loading` defaults to false and applies to Loaders in
the current VM context. With the restriction enabled, `loadBytes` raises
`SecurityError #2111` for validated AVM1 bytes before queuing the load.
`load` reports a rejected resolved AVM1 SWF through `IOErrorEvent.IO_ERROR`
before the child is attached or started. The existing AS3 and image paths
remain available. [Byte policy](../src/avm2/loader_security.cpp) ·
[Resolved SWF](../src/avm2/loader_content.cpp)

### URLRequest options

A request starts with method `GET`, content type
`application/x-www-form-urlencoded`, its own empty `requestHeaders` array
and null `data` and `digest`. The `method` setter accepts `GET`, `get`,
`POST` and `post` and preserves the spelling. Other values raise
`ArgumentError #2008` before replacing the old value.

The mounted VFS reader accepts `GET` and `get` with null `data` and
`digest` and empty or null `requestHeaders`. `Loader.load`,
`URLLoader.load`, `URLStream.load`, `Sound.load` and `sendToURL`
check these options before starting file access. An incompatible request
raises `ArgumentError #2008`.
[Request implementation](../src/avm2/url_request.cpp) ·
[Fixture](../tests/fixtures/avm2/demo/Player9URLRequestMovie.as)

## Explicit application domain

Pass `new LoaderContext(false, new ApplicationDomain(ApplicationDomain.currentDomain))`
as the second argument to `load` or `loadBytes` when the caller needs the
domain object before loading. The operation retains that domain object when
queued. Later writes to the context affect later requests. FlashVM binds the
loaded ABC plan to the selected domain before running the first frame.
Definition lookup follows the parent passed to `ApplicationDomain`.

Several SWFs with distinct definitions can share the same application domain.
`hasDefinition`, `getDefinition` and `getDefinitionByName` search its members
in load order and then search the parent. The reflective lookup includes
public script functions and data slots. A retained domain keeps definitions
after content is unloaded. An unresolved exact public package QName can read
a package slot, call a package function or use a class already registered by
another SWF in the shared domain or a parent. The exporting script initializes
on access. Imported functions and classes have the same identity as the
reflected values. Assignments to a mutable exported slot use its declaring
script's type. Construction with an imported class uses its own SWF dictionary.

Non-overriding method parameters and return types can use these exact imported
class names. The same lookup applies to named class checks and conversions
performed by `is`, `as` and ABC `coerce`. Type checks with a class value use
its declaring plan. Applying a named type that is missing raises VerifyError
#1014. Passing an incompatible object to a typed parameter raises TypeError
#1034. An exception handler can match an imported class and assign the value
to its typed catch slot. Handler lookup uses the linked class metadata, so
looking for a match does not run an exporting script. Missing types fall
through to the next handler. Instance, static, script and captured slots can
declare an imported class. They keep the null default and check the visible
class identity before assignment.

An instance or class token from another SWF exposes its declared public
fields, accessors and methods. Named access and computed string names use
the receiver's defining plan. A bound method retains the original receiver.
Instance lookup follows the verified lineage in that plan, and a class token
exposes its own static members. The shared-domain test checks reads and writes,
calls through a bound method, rejected writes to constants and a call after the
defining SWF is unloaded. Dynamic Object and display subclasses use the same
storage for public string access, `in`, `for..in`, `for each..in` and `delete`
when a different SWF holds the instance. Fixed traits stay out of dynamic
enumeration and cannot be deleted. Before it attaches the new SWF, Loader
resolves an external base class in the selected domain and its parents. The
derived instance retains that exact class and uses the declaring SWF's field
layout. Both `load` and `loadBytes` use the same linker. See the supported
override signatures and namespaces in the inheritance reference.
[Inheritance](AVM2_INHERITANCE.md#bases-from-another-swf) · [Shared-domain fixture](../tests/fixtures/avm2/demo/LoaderDomainPeer.as)

For `loadBytes`, only `LoaderContext.applicationDomain` applies.
`checkPolicyFile` and `securityDomain` have no effect on a memory load.
The loader still applies its byte admission policy to content in the
caller's sandbox. The supported URL `load` context uses
`checkPolicyFile = false` and `securityDomain = null`.
PNG, JPEG, GIF and AVM1 loads leave the supplied domain available for AS3.
[Player 9 context contract](https://www.oefathaiembdc.org/action%20script/ActionScriptLangRefV3/flash/display/Loader.html#loadBytes()) ·
[Context and byte admission](../src/avm2/loader.cpp) ·
[Domain binding](../src/avm2/library_domains.cpp) · [Independent domains](../tests/fixtures/avm2/demo/LoaderDomainMovie.as) · [Shared domain](../tests/fixtures/avm2/demo/SharedLoaderDomainMovie.as)

## Intrinsic content metadata

`BitmapData.transparent` reflects the source format for PNG and JPEG loaded
through `Loader`. JPEG and PNG without alpha or `tRNS` produce opaque data.
PNG with alpha or `tRNS` produces BitmapData with alpha support. The two providers in the
original SWF 9 reference check complete reads and incremental reads in both
execution modes. [Bitmap publication](../src/avm2/loader_content.cpp) · [Reference runner](../tests/reference/avm2_loader_reference.cpp)

| `LoaderInfo` property | Value after initialization |
| --- | --- |
| `width`, `height` | Original SWF stage size or decoded image size, in pixels. Display transforms leave these measurements unchanged. |
| `frameRate` | Frames per second from the SWF header, including the fractional part. |
| `swfVersion` | Integer version from the SWF header. |
| `actionScriptVersion` | `2` for AVM1 and `3` for AVM2 content. |

Reading these properties before publishing content raises Error #2099.
PNG, JPEG and GIF expose their dimensions. Their three SWF-specific
properties raise Error #2098. The fields are available to `INIT` listeners.

The main SWF has its own stable `LoaderInfo` with `loader == null` and
`content` set to the document root. Its byte counts use the input file
size, including when a CWS was decompressed in memory. An attached child
uses the `LoaderInfo` from its nearest loaded root. Detaching an ordinary
child from that tree returns its `loaderInfo` to null.
[Root metadata](../src/avm2/loader_info.cpp) ·
[FWS and CWS lifecycle test](../tests/avm2_loader_stream.cpp)

Starting a new URL `load` detaches the existing content and clears its
metadata before the call returns. Listeners can submit a newer request from
removal or unload callbacks. The reused `LoaderInfo` identifies itself as
`[object LoaderInfo]` and reports the new content after initialization.
[Loader submission](../src/avm2/loader.cpp) · [Metadata dispatch](../src/avm2/loader_values.cpp) · [SWF header storage](../src/swf/stage_header.hpp) · [Reference fixture](../tests/fixtures/avm2/demo/LoaderMetadataMovie.as)

## Events

| Type | When it is delivered |
| --- | --- |
| `Event.OPEN` | The request is about to consult the VFS or process its memory snapshot. |
| `ProgressEvent.PROGRESS` | One stream chunk or the complete buffered source has arrived. The event and its clones hold a snapshot of both counters. |
| `Event.INIT` | The Bitmap is attached, or the imported SWF child has executed its first frame. |
| `Event.COMPLETE` | Initialization succeeded and listeners have left the load active. |
| `IOErrorEvent.IO_ERROR` | The provider rejected the resource or FlashVM rejected its format, decoding or initialization. Read `text` for the diagnostic. An uncaught script exception follows the VM's host exception path. |
| `Event.UNLOAD` | The previous content was removed by `unload` or before a replacement starts. At this point `content` is null. |

`addEventListener(type, listener, useCapture = false, priority = 0, useWeakReference = false)`
accepts an AS3 function. A strong subscription retains the listener.
`useWeakReference` leaves the function collectible. Calls follow signed
priority and registration order, and a duplicate keeps its existing settings.
`removeEventListener(type, listener, useCapture = false)` uses the method's
domain, receiver and method identity. `hasEventListener(type)` reports a
matching live registration. Target dispatch takes a snapshot of live listeners.
[Listener registration and delivery](../src/avm2/loader_events.cpp)

Read `type`, `target` and `currentTarget` on an event. Both targets are its
LoaderInfo, and `bubbles` and `cancelable` are false. A progress event retains
its byte counts and an I/O error retains its text. A request made by a
listener runs on a subsequent tick. Cancelling during an event suppresses
later events for that request. A loaded movie and the movies it loaded lose
pending work when their loader lifetime ends. Detached content remains
reachable while code explicitly references it. A host listener on that
child can still receive frame broadcasts.
[Lifetime tokens](../src/avm2/loader_scope.cpp) ·
[Loader events regression](../tests/fixtures/avm2/demo/LoaderEventsMovie.as)

## VFS and execution

Styx opens a mounted VFS file once and holds its fid for the active request.
A project file from the exact-path in-memory overlay uses the complete-buffer
reader. Host applications can install either reader. The mounted reader
supplies the canonical path on open. On multiplexed and sequential Styx, a worker
walks, opens and stats the file and performs the reads. The owner polls
for pending metadata and data on successive ticks. Each eligible tick can
publish one confirmed chunk. The request fits both the remaining input buffer
and the opened fid's effective I/O unit. Libstyx derives that unit from the negotiated
`msize` minus its header reserve and any smaller nonzero `iounit` returned
by the server. On hosted builds each endpoint can set its local `STYX_MSIZE`
ceiling in bytes. Short replies advance by their confirmed byte count. The adapter
checks EOF after the final data reply. SDKs without support for polled reads
on the active transport use synchronous reads. The SWF stream validates its header and
root tag extents as bytes become available. CWS inflates into canonical FWS
on each received chunk, including when a chunk splits the header or zlib
trailer. With image codecs enabled, PNG, single-frame GIF and Huffman JPEG
decode into private pixel buffers as encoded data arrives. PNG validates chunk
boundaries and CRCs. GIF preserves its dictionary across sub-blocks. Progressive
JPEG accepts fragmented scans. Arithmetic JPEG parses its header incrementally
and decodes its scans when the full input is available. The context memory limit
covers the encoded, inflated and RGBA buffers held by pending streams. One image
can allocate up to 4 MiB of RGBA. Progress reports encoded bytes. SWF import,
bitmap attachment and `INIT` wait for the full input and verified EOF.
Memory loading keeps `LoaderInfo.url` null. Nested relative paths use the
originating movie's base. [Stream reader contract](FVM_SWF_SET_LIBRARY_STREAM_READER.md) · [Styx adapter](../src/styxrpc/movie_stream.c)

Requests, ordinary callbacks and fields are strong edges for the background
collector. The owner releases the file when the request completes, fails or
is superseded. Cancellation from an event callback retires the stream when
the active turn returns. The worker flushes a multiplexed request. On a
sequential session it lets the current RPC finish under its deadline and discards
the reply. Both workers release the fid independently of the VM's next tick.
A listener registered with `useWeakReference` leaves its callback collectible.
[Native image import](../src/avm2/loader_content.cpp) · [Image regression](../tests/avm2_tab_image.cpp)
[AVM2 roadmap](AVM2_ROADMAP.md)

## URL data from VFS

`URLLoader.load(request)` and `URLStream.load(request)` capture the calling
movie's VFS base and queue the request. After the provider confirms the size,
listeners receive `open`, then one `progress` per confirmed nonempty read.
`bytesTotal` is the announced extent. `bytesLoaded` grows by the acknowledged
count. The transport selects the effective I/O unit from the negotiated
`msize` and the opened fid. The context accounts pending buffers against its
memory budget. An empty file completes after confirming EOF.

`URLLoader` supports text, binary and URL-encoded variables. Its `data` is
published for `complete`. `URLStream.bytesAvailable` counts unread confirmed
bytes, and reads beyond that prefix raise EOFError. `connected` becomes true
at `open` and false at completion or failure. After completion the unread
bytes remain available. `close()` cancels the queued request and clears an
open stream's buffer. Another call to `load` replaces the pending request
and starts with a new buffer. Endian and object encoding survive a reload.
A retired movie domain cancels the requests it started.

[Transfer implementation](../src/avm2/library_data_job.cpp) ·
[Callback regression](../tests/fixtures/avm2/demo/Player9ServicesMovie.as) ·
[Mounted Styx regression](../tests/styxrpc/avm2-url-stream.c)

## Reproduce the playback test

The Flex document queues two requests for one Loader, changes the request
object again, and cancels another Loader from its `open` callback. Its first
child requests a SWF from its own directory. The document replaces its
content, receives an `ioError` on failure, loads a good replacement and
then unloads it. The fixture collects between ticks and also replaces the
entire main document with pending work in the old one.
[AS3 sources and build commands](../tests/fixtures/avm2/README.md#build-loader-fixtures)

Build `flashvm_tests_avm2_loader` with `FVM_BUILD_TESTS=ON`. Run
`ctest -R avm2_loader --output-on-failure` in the build directory. On Unix with
the Styx SDK, `flashvm_tests_styxrpc_avm2_movies` checks the request sizes and
byte progress with `msize` values of 256 bytes, 500 bytes, 128 KiB, 8 MiB and 16 MiB.
The 256-byte profile reads a 2,048-byte movie in eight 232-byte replies and a
192-byte reply. The 8 MiB profile reads an 8 MiB movie in one 8,388,584-byte
reply and a 24-byte reply. Both profiles check the final EOF probe. The
500-byte profile also exercises a positive short reply. When the client
proposes 32 MiB and the server offers 16 MiB, the 16 MiB movie arrives in
one 16,777,192-byte reply and one 24-byte reply before EOF. A second
test holds a live `Tread` while advancing playback and dispatching mouse input.
The multiplexed case also reads metadata for a second file on the same session.
The same five transfer profiles run over sequential and multiplexed Styx.
Both sessions cancel on root replacement and check fid cleanup in the
interpreter and JIT.
[Memory provider test](../tests/avm2_loader.cpp) · [Styx VFS test](../tests/styxrpc/avm2-movies.c)

The Linux test with the bundled SDK also serves the 2,048-byte movie in a
128 KiB session with `Ropen.iounit` set to 333 bytes. The same Loader receives
six 333-byte replies and a 50-byte reply before its EOF probe in both engines
and on both transports.

The SWF 9 corpus loads a branch and leaf through two VFS requests inside one
application. Unloading the branch cancels a task started in the leaf and
suppresses that task's completion callback. A frame listener installed by
the outer movie still receives an event from the retained detached leaf.
[Lifetime fixture](../tests/fixtures/avm2/demo/WorkerLifetimeMovie.as)

The [stream fixture](../tests/avm2_loader_stream.cpp) checks encoded counters,
split headers and trailers, an early EOF, invalid declared lengths, corrupted
trailers and trailing data. It also checks cancellation inside `PROGRESS` and replacing the root
mid-stream. Run `flashvm_tests_avm2_loader_stream` with `LoaderStream-false.swf`
and `BytesChild-false.swf` from `build-loader-bytes.sh`. Repeat with the `true`
variants for CWS.

The image-codec corpus checks both builds of `LoaderImageMovie` and
`LoaderCodecMovie`. The provider splits PNG, GIF, baseline JPEG and progressive
JPEG into seven-byte replies. The tests check encoded progress, exact RGBA
values and an error on a truncated replacement. The codec test also feeds GIF
and JPEG one byte at a time and checks early pixel allocation, budget failure,
GIF dictionary resets and arithmetic JPEG compatibility.
[Corpus setup](SWF9_COMPLETION.md#source-built-playback-corpus) ·
[PNG regression](../tests/avm2_tab_image.cpp) · [GIF/JPEG regression](../tests/image_codecs_avm2_stream.cpp)

The [memory load test](../tests/avm2_loader_bytes.cpp) submits a ByteArray at
its final position, modifies it immediately and checks the deferred load.
It also checks an empty buffer, cancellation, invalid SWF, PNG pixels and
first-frame initialization. [Test sources](../tests/fixtures/avm2/README.md#memory-loader-and-source-debugging)

Local AVM2 policy — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:65](../include/flashvm/avm2_api_profile.h#L65) |
<!-- source-links:end -->
