# Load a Dis library from the live VFS

Continuation / plan: [AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](AIR_COMPATIBILITY_ROADMAP.md).

[Русский](STYX_RPC_LIVE_DIS.ru.md) · [File handles](STYX_RPC_OS.md) · [Native tasks](ASINC_VFS.md) ·
[DisVM launch options](../../disVM/runtime/TERMINAL-LAUNCH-CLI.md)

In the paired Linux64 player, pass `--live-dis-load` on the DisVM mount
command after `--at` and `--assets`, when supplied. Use a compatible native-cell
`.dis` library under the shared workspace. Enable this session option for a
trusted peer allowed to load and invoke the workspace's Dis code.

In the working directory that contains the library and the Limbo bootstrap,
run the pair with your installed player path:

```sh
disvm --styx-local-pair /path/to/flashvm_styx_player --no-jit -- --live-dis-load -- --no-jit app.dis
```

```actionscript
var source = vfs.open("/library/counter.dis");
var counter = source.load();
source.close();
var answer = counter.next(41);
os.unload(counter);
```

`load()` takes no arguments. On an ordinary `.dis` handle it resolves the
current file through the paired DisVM's VFS, checks its compiled exports
and returns a typed proxy. The byte cursor stays at its original position.
Each successful load owns a distinct instance. A later load resolves a
replacement at the same path, while the first proxy keeps its methods and
mutable state. Closing the source file leaves the proxy usable. The proxy
and any returned channels keep its owner alive until their last reference
is released or the session closes. Use [`os.unload(proxy)`](STYX_RPC_UNLOAD.md)
to release that proxy explicitly. Channels already returned retain the
generation until they close, including after the proxy is unloaded.

The checked proxy uses the [value types and lifetime rules](STYX_RPC_VALUE_TYPES.md) of each discovered method. The [paired example](../../lib/styxrpc/examples/disvm/TYPED_VALUES.md) demonstrates copied arrays, a returned ref and a live channel from one loaded image.

The stock playback owner and every `asinc` task have distinct reverse
PIDs and argument buses. A direct call on a live Dis image suspends the
SWF script and runs its transport on a native thread. The owner services
native `.prog` requests and staged reverse file read/write callbacks.
The callback runs outside the Styx parser and can invoke the same live
export, including `int → int` and `big → big`. While the primary Dis
worker is blocked in native VFS descriptor I/O, the nested call can use
a separate worker with its own reply and cancellation. A live module
allows up to eight additional workers and the reverse server allows
eight active callback levels. The reverse server rejects unrelated
services and another operation on the same active fid. Run work in an
`asinc` task when playback must advance during the call. [Paired callback example](../../lib/styxrpc/tests/flashvm/REENTER.md)

The live image adapter allows up to 5000 ms of reply polling after a confirmed submission. Each Styx operation also has its own transport deadline.

A task's [`cancel()`](ASINC_CANCEL.md) stops a pending `.dis` load.
This covers opening the load service, submitting the path, waiting for
readiness, capturing the generated directory and checking its exports.
The paired client sends `Tflush` for the pending Styx request and retires
its temporary fids. Once DisVM receives the request's clunk, it retires
the request and interrupts a cancellable source read. Flush acknowledgement
and deferred cleanup use the session's deadlines.

For a checked method, cancellation also covers the module walk, profile
and marker reads, and function open. A call stopped at these stages
submits no method request. After a request write the peer's effects
remain uncertain. The client closes a submitted call fid before revoking
its borrowed channel arguments. A scoped Dis method can unwind from a
local send, receive or `alt` on close. Earlier queue transfers may have
happened already, and unscoped Dis code can continue. A complete reply
received before the flush acknowledgement keeps its normal outcome.

A [positioned Limbo file](../../disVM/runtime/STYX-NODE-OFFSETS.md) can
serve an image if it has the true byte length and read and execute
permissions. Publish it from an owner that can respond while the caller
loads. A read cancelled after delivery expires its ticket.

A compiled `fn(big): big` takes one exact ActionScript Number between
−9007199254740991 and 9007199254740991, inclusive, or a signed decimal
String in the range from −9223372036854775808 to 9223372036854775807.
The return is a Number in the smaller range and a canonical decimal
String otherwise. A compiled `fn(int): int` takes and returns an exact
signed Int32 Number. Argument conversion can throw before sending.
A failed remote invocation raises an ActionScript exception.

The existing proxy checks the entire advertised interface. An unsupported
contract, a refused image, a missing service or an expired load request
fails the call. The session supports up to 32 concurrent loading or
retained generations, with the underlying Styx walk budget also applying.

Run [the paired test](../../lib/styxrpc/tests/flashvm/mixed_pair.py) with
`--live-dis` and the built player, DisVM, Limbo, AS2, FIR and SWL tools.
Add `--jit` or `--tcp` for those variants. The test rebinds the VFS while
holding an old proxy and checks scalar, string and channel calls. It
checks reuse beyond the slot limit, explicit unload with a live channel
and cancellation while the image owner is still holding a read.
Use `--cancel-dis-call` to check cancellation of three concurrent
typed calls parked on local Dis channels. The same test calls an
independent proxy before and after the cancellation.
Use `--cancel-dis-channel` to check pending sends, receives and selections
on result channels that outlive their unloaded proxies.
Use `--cancel-dis-setup` to hold the load control open,
generation stat, interface read, scalar open and typed method open. Each stop follows a read on a
neighboring fid. The test checks the exact flush tags, absence of early
method writes and successful new calls on the same connection.
Use `--cancel-channel-setup` for the channel admission test. It holds
replies to named service open and enrollment, typed bus walk and open,
and module token authentication. It checks that no cancelled guard was
written, the named enrollment is retired, and fresh operations succeed.

Discovery also accepts compiled value lists and scoped schemas that combine graph values with a channel. A live-loaded method uses the same codecs as the standalone SDK. For access to a published backing variable, open the [live VFS binding](STYX_RPC_LIVE_VARIABLES.md) through the session.

[Paired example](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md)

A module compiled with field names also accepts ordinary AS2 Objects in supported `ref ADT` positions. The names are checked on the same held directory as the interface. [Named ADT binding](STYX_RPC_NAMED_ADT.md)

Read the held public declaration and named constants with [`moduleInfo`](STYX_RPC_MODULE_INFO.md).
