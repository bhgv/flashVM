# ActionScript variable references

[Русский](AS_VARIABLE_REFS.ru.md) · [AS2 compiler](../../compiler/as2/view/README.md) · [Executable check](../tests/styxrpc/peer-ref.as)

A [named-channel ref can carry a nested path](STYX_RPC_NAMED_PATH_REFS.md) within a shared cell.

In the AS2 view profile, `ref counter` captures an existing root movie
variable. `ref model.count` captures the evaluated owner and its own property
name. `ref rows[index]` also captures the evaluated owner and a computed key.
The key is evaluated once at capture. The same captured slot is used if the
variable holding the index later changes. Expressions such as `ref (counter + 1)`
have no storage and are rejected.

```actionscript
var source = [1, 2, 3];
var ch = new Channel(1);
var accepted = ch.send(ref source);
var view = ch.recv();
view[2] = 99;
view = [4, 5, 6];
var observed = source[2]; // 99
var closed = ch.close();
```

`ref [1, 2, 3]`, `ref 2` and `ref "text"` evaluate the literal once and store it
in a private cell. The reference keeps that cell alive. Within one context
`view[2] = 99` reaches the original Array. An ordinary Array can grow when
a write targets a new index under the usual ActionScript rules.

Assigning a whole value to `view` replaces its local binding. Assigning a
new reference to the same name points it at the new cell. `ref view`
recaptures the current binding. To assign to the received cell itself,
receive the reference into an own object field and assign through that
field. [Field write example](STYX_RPC_NAMED_RECV.md)

Within one context, `[17, ref counter]` stores an ordinary value followed
by a live slot for `counter`. Reading or assigning the second element
accesses the source slot. A dense Array sent on a
[named channel](STYX_RPC_NAMED_VECTOR.md) preserves its explicit direct
reference slots. Use `send(ref rows[index])` to pass a single live slot.

In a paired session, `new Channel(capacity)` creates an
[anonymous UniBus channel](ACTIONSCRIPT_EXTENSIONS.md#channels).
Send ordinary values and live references in one message, such as
`ch.send([17, ref counter])`. A peer can open the same channel using
its delegated `ch.token`. Its independent cell leases survive channel close.
A read followed by a write uses two operations.

[VFS named channels](STYX_RPC_NAMED_SEND.md) also publish fresh writable
slots on the StyxRPC session. A slot may hold a scalar or a serializable
graph. Plain Arrays and Objects support [live member paths](STYX_RPC_NAMED_PATHS.md).
Other graphs read as snapshots. Assignment through a bound field replaces the whole cell.
Existing Array elements and Object properties are supported. In an Array,
`1` and `"1"` identify the same element. In a native table, these are
two independent slots. Capture an existing own numeric entry with
`ref table[index]`. The supported AS numeric indices are integers from
0 through 4,294,967,295. The C table API preserves its existing integer key type.

`table[aliasIndex] = port.recv()` can bind a reference at an unused numeric
index of a native table. Reads, writes and subsequent reference capture
use the same cell. Removing a numeric entry with `delete table[index]` drops
that binding. A peer with its own live cell lease can still access the cell.

An ordinary `port.send(table)` reads supported live slots into a detached
graph. The receiver sees their values as ordinary stored entries. The
[named-channel snapshot rules](STYX_RPC_NAMED_SEND.md) apply to nested tables,
arrays, and objects as well. Use `ref` to forward a live slot itself.

[Paired AS](../../lib/styxrpc/tests/flashvm/named_exchange.as) ·
[Rebinding test](../../lib/styxrpc/tests/flashvm/named_ref_bindings.as) · [Paired Limbo](../../lib/styxrpc/tests/flashvm/named_pair.b) ·
[C table API](../include/flashvm/table.h).

## AS3 in SWF 9

Import `flashvm.Ref` for ABC running on AVM2. `new Ref(value)` creates a
private writable cell and initializes it with the supplied value.
`new Ref(owner, key)` captures one own slot of a native Table, Array,
Object or a shared cell view. It also accepts an existing own public
dynamic property or a public mutable instance field declared as `*` on
an authored class based on Object. Supply the class itself as owner to
capture its own public mutable static field declared as `*`. The key is
evaluated at construction.
The declared field can also have type `Boolean`, `Number`, `int`, `uint` or
`String`. Ordinary field assignments and writes through its original `Ref`
apply the field's AS3 coercion. A local cell retains that conversion when
passed between tasks. Named Styx exchange publishes these fields as checked
primitive cells with a compatible SDK and registry. A received Styx lease
accepts values already in the field's declared domain. The registry rejects
an incompatible write or conditional replacement and preserves the current
value and revision.
[Typed cell protocol](../../lib/styxrpc/reference/cell_create_typed_until.md)

Public mutable fields whose declared type is an authored class or interface
also support a `Ref`. The reference retains the declaring ABC domain and
uses the field's assignment check, including for a type imported from a
different SWF. AVM2 tasks and local channels can transfer these leases
within one process. A worker copies the exact plans needed by the declaration
and the initial value. Classes from independent application domains keep
distinct identities even when their names and SWF bytes match.
[Assignment check](../src/avm2/slot_types.cpp) ·
[Class identity fixture](../tests/fixtures/avm2/demo/WorkerDomainsMovie.as)

An unset wildcard field reads as `undefined`. Ordinary writes to the
declared field and writes through the lease share the same cell.
Use `ref.value` to read or replace the current value. A slot of type
`Ref` holds the reference object and can be reassigned to another cell.
Assigning a `Ref` to an ordinary AS3 Object property or Array element keeps
the same reference. Read or write its cell through the stored reference's
`.value`. Changing the container slot changes which reference it stores.

```actionscript
import flashvm.Ref;
import flashvm.Table;

var table:Table = new Table();
table.amount = 7;
var amount:Ref = new Ref(table, "amount");
amount.value = 42;
trace(table.amount);
```

In a standalone FlashVM, pass a direct `Ref` to a task, return one from a
task or send one through `new Channel("local", capacity)`. The first
transfer attaches the source's writable data slot to a native cell.
The receiving `Ref` has its own lease. It can outlive the source slot,
the source context and the channel. The cell stores a primitive or a
portable graph without live capabilities. Reading a graph yields a
snapshot. After editing a snapshot, assign it to `ref.value` to publish
the replacement. Each read or write is a separate operation. Use a
shared `Mutex` when a read and a write belong to one critical section.

An attached StyxRPC session carries named-cell leases for exchanges
with Limbo and for task references issued by that session. Limbo uses
the cell's revision to detect conflicting edits. A lease is valid while
its issuing session is active.

A class-typed cell sends the entire FVMG snapshot. In another FlashVM
process, `ref.value` is null or a snapshot object. Use
`ref.value.data` to read a detached graph of the saved data. Class
fields are stored as indexed ABC slots. Each access to `data` returns
a fresh copy. Set `ref.value` to the snapshot object itself to reinstall
all of its original bytes. In Limbo, `Cell.getval()` reads the detached
graph and `Cell.get()` returns the complete frame for `set` or `commit`.

The creator fid approves the latest two non-null snapshots. Another
lease may select either complete snapshot or null, including by
conditional write. New or edited graphs require publication by the
creator. The issuing process matches the full frame and restores the
object with its own exact ABC bindings. Access can wait for Styx. After
an uncertain write, a fresh fid can read the registry's selected graph.
[Authored cell protocol](../../lib/styxrpc/reference/cell_create_typed_until.md) ·
[Paired exchange](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/AuthoredCellExchange.as)

A receiver can [offer a full replacement graph](AS3_REF_OFFER.md). The
creator [takes the pending graph](AS3_REF_RECV_OFFER.md), validates it and
constructs the typed value in its own heap. It then
[commits against the offer's revision](AS3_REF_COMMIT_OFFER.md). A racing
write preserves the newer value. Limbo uses `Cell.offer(revision, graph)`
on the attached lease, `Cell.recvoffer()` and `Cell.commit` on the creator.
[Wire protocol](../../lib/styxrpc/reference/named_cell.md)

Each class-typed lease holds the unambiguous ABC plans already present in
its receiving heap. Each read makes an independent snapshot. Portable authored
objects can contain data with shared references and cycles. A replacement
requiring a plan absent from a current holder, an incompatible class, or a
nonportable resource raises `TypeError` 1034 and preserves the previous
snapshot. A task launch with an unsupported initial value raises the same
error before exporting the cell.
[Snapshot implementation](../src/capi/local_class_cell.cpp) ·
[Failed replacement fixture](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as)

An exported dynamic property remains visible through `in` and
`propertyIsEnumerable` with its existing attributes. Its assignments
write through the published cell. Deleting the property drops that binding.
After recreation, writes to the new property and to the received lease
are independent. [Implementation](../src/avm2/instance_access.cpp) ·
[Local task fixture](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as) ·
[Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/bridge/StaticCellMovie.as)

`value is Ref` checks for an actual live reference. `value as Ref` keeps
the same lease on success and yields null for another value. The Flex
SWF 9 fixture uses both on a reference received from DisVM and invokes
a typed interface method to update its cell.
[Paired interface fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md)

Native AS3 Build and Debug accept `ref name` for mutable locals of type
`*`, Boolean, Number, int, uint, String, and authored class and interface
types. Reads and writes through the local name and each `Ref` address the
same cell. A primitive reference can outlive the source method and travel
to a task. A class-typed lexical reference also travels through a local
AVM2 task and retains the activation slot's declaration. Read the updated
value through either the local name or a returned lease.

```actionscript
var amount:int = 7;
var shared:Ref = ref amount;
shared.value = 42.75;
trace(amount);
```

The example traces `42` because both forms of assignment use the declared
`int` type. The compiler emits typed activation traits for these bindings.
ABC with access to an activation object can explicitly construct a `Ref`
from the object and an existing public writable slot name. Precompiled ABC
can call [`Ref.lexical(name)`](AS3_REF_LEXICAL.md) to bind a named activation
slot in its current lexical chain.
[Build and Debug regression](../tests/fixtures/avm2/project/asinc/DefaultsDocument.as3) ·
[Activation storage](../src/avm2/activation_slots.cpp)

[Tasks](ASINC_RUN.md#as3-in-swf-9) · [Named channels](AS3_CHANNEL_OPEN.md) ·
[Local lease test](../tests/local_ref_cells.cpp) ·
[Paired Limbo test](../../lib/styxrpc/tests/flashvm/avm2_cells.b) · [AVM2 roadmap](AVM2_ROADMAP.md#5-flashvm-extension-parity)
