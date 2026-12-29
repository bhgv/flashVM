# SWF 10 typed containers and AMF3

[Русский](AVM2_SWF10_CONTAINERS.ru.md) · [Runnable tutorial](../examples/actionscript/swf10_typed_data/README.md) · [Progress](SWF13_3D_PROGRESS.md)

<a id="vector"></a>
## Vector

[Type binding](../src/avm2/vector_types.cpp), [storage and checked writes](../src/avm2/vector_value.cpp), [conversion](../src/avm2/vector_conversion.cpp), [methods](../src/avm2/vector_methods.cpp), [splice](../src/avm2/vector_splice.cpp), [callbacks](../src/avm2/vector_callbacks.cpp).

The supported leaf types are int, uint, Number, *, Object, String and flash.geom.Vector3D. A second Vector level is supported for these seven types. TypeName and applytype resolve the same exact specialization, including forward references; a third level is unsupported. New rows and object types default to null. Numeric leaves default to zero; * elements also default to null. Assignment and casts enforce the element type. References are managed in the owning context and stay reachable through the Vector until removed or the container becomes collectible. Methods use the shared AVM2 native path in both execution engines, including callback re-entry and work budgets.

| API | Arguments, result and ownership |
|---|---|
| new `Vector.<T>(length=0,fixed=false)` | Allocate dense typed storage; length and memory are checked. [Source](../src/avm2/vector_value.cpp#L258). |
| `Vector.<T>(source)` | Convert supported Vector, Array or array-like source to typed storage, or reuse compatible Vector where appropriate. [Source](../src/avm2/vector_conversion.cpp#L18). |
| length; fixed | Read/update length or fixed flag; a fixed length cannot change. [Source](../src/avm2/vector_value.cpp#L330). |
| v[index]; assignment; delete; in | Checked dense indexes. Valid assignment converts to element type, numeric deletion succeeds without removing the element. [Source](../src/avm2/vector_value.cpp#L330). |
| push(...items); unshift(...items) | Insert at end or beginning, return length. [Source](../src/avm2/vector_value.cpp#L383). |
| pop(); shift() | Remove last or first element and return it. [Source](../src/avm2/vector_value.cpp#L383). |
| concat(...vectors); slice(start=0,end=...) | Fresh typed copies with shared object element references. [Source](../src/avm2/vector_methods.cpp#L195). |
| splice(start,deleteCount,...items) | Replace elements in place, return a typed Vector of removed elements. [Source](../src/avm2/vector_splice.cpp#L68). |
| join(separator=","); toString(); toLocaleString() | Format elements as String. [Source](../src/avm2/vector_methods.cpp#L195). |
| reverse(); sort(compareOrOptions) | Reorder receiver; numeric or other supported Array ordering, or callback. [Source](../src/avm2/vector_value.cpp#L383). |
| indexOf(value,fromIndex=0); lastIndexOf(value,fromIndex=...) | Return matching index or -1. [Source](../src/avm2/vector_methods.cpp#L195). |
| map(callback,thisObject=null); filter(callback,thisObject=null) | Invoke callback(value,index,vector) and return typed mapped or selected elements. The legacy AS3 namespace map can discard its result. [Source](../src/avm2/vector_callbacks.cpp#L58). |
| every(callback,thisObject=null); some(callback,thisObject=null) | Return Boolean, short-circuit on decisive result. [Source](../src/avm2/vector_callbacks.cpp#L58). |
| forEach(callback,thisObject=null) | Visit elements through the callback, return undefined. [Source](../src/avm2/vector_callbacks.cpp#L58). |

Index errors follow the checked Vector range path; attempts to change fixed length raise #1126. Incompatible references raise #1034; callback errors propagate. Callback execution is synchronous inside the owner VM and may mutate the vector; limits prevent unbounded work. See the regression fixtures for supported callback/alias cases. There is no cross-context Vector sharing.

<a id="dictionary"></a>
## Dictionary and weak keys

[Native Dictionary](../src/avm2/library_dictionary.cpp) stores object identity separately from textual/numeric keys. new Dictionary(weakKeys=false) creates a managed map. Read and write with bracket notation, use in to check existence, delete to remove keys and for/for each to enumerate. Strong keys retain objects. Weak object keys are observed without rooting them; after key retirement the associated value edge is removed and an otherwise unreachable value is reclaimed on a subsequent collection. A strong path from value back to key can keep it alive. Do not rely on deterministic weak-key retirement time. The owner VM serializes native operations; no explicit free is required. Only serializable object/string keys and the documented integer conversion below are accepted for AMF3 writes.

The [exact-key index](../src/avm2/dictionary_index.cpp) uses hash buckets
and checks the original typed key on a collision. Thus 0, "0" and false can
coexist. Both signs of zero refer to one entry and all NaN keys compare equal.
String hashing reads the counted bytes, including embedded zeros. A lookup
takes an expected constant number of probes plus the cost of the key bytes.
Colliding keys can require a longer chain. Prefix and full-text queries have
no special operation on Dictionary.

The managed pairs remain authoritative. After AMF3 decoding, the first lookup
can build the index in one pass over the pairs and their keys. If initial index
allocation fails, ordinary operations can still scan those pairs. The smallest
vacant slot is reused after deletion or weak-key retirement. Enumeration
stops at the allocated slot range. [Watch](../src/core/debug_snapshot_dictionary.inc)
keeps the insertion-order iterator only during one stopped-owner page.
[Regression and native lookup timings](../tests/avm2_dictionary_index.cpp) ·
[Register JIT execution](AVM2_ROADMAP.md#dictionary-probes)

<a id="amf3"></a>
## ByteArray object encoding 3

[Vector AMF3](../src/avm2/vector_amf.hpp), [reader](../src/avm2/amf3_read.cpp), [writer](../src/avm2/amf3_write.cpp), [Dictionary keys](../src/avm2/amf3_dictionary.hpp).

| API | Contract |
|---|---|
| new ByteArray(); objectEncoding | Allocate an empty managed numeric/byte buffer; set encoding 3 for AMF3. [Source](../src/avm2/byte_array.cpp#L268). |
| writeObject(value) | Serialize supported graph at position; preserve sharing/cycles. Encode typed int/uint/Number/*/Object/String Vectors with markers 0x0d–0x10, and Dictionary with 0x11 starting at SWF 10. [Source](../src/avm2/byte_array.cpp#L384). |
| position; length | Select read/write cursor; query byte length. [Source](../src/avm2/byte_array.cpp#L313). |
| readObject() | Decode one graph from position with new managed objects and shared identity within that graph. [Source](../src/avm2/byte_array.cpp#L384). |

Fixed flags and object references survive supported Vector round trips. String vectors use object marker 0x10. The wire name is the registered class alias, not a hardcoded name: an unregistered String vector decodes as Vector.<Object>; register a non-empty alias for String in the reading and writing context to preserve the type. The current registry chooses its first matching nonreserved alias; historical multiple-alias replacement behavior and unknown-alias fallback remain incomplete. Dictionary preserves weak flag, string/object keys and repeated references. int32 keys are encoded as decimal strings; a simultaneous key with the same spelling raises #2004 and the prior buffer, position and map remain unchanged. Other primitive Dictionary keys are rejected by this partial codec. Vectors with Vector3D or nested typed elements cannot be written in this version. Malformed input, unsupported aliases, bounds, depth and memory failures are propagated through the existing exception path. No AMF0 Dictionary or new SOL/transports are claimed. ByteArray stays in its owner context; serialization is synchronous and budgeted. Worker-shared ByteArray is a later roadmap task.

See the [String Vector tutorial](../examples/actionscript/swf10_string_vectors/README.md) for exact expected AMF3 bytes, alias registration, coercions and nested storage. The codec uses the native API profile as well as the SWF container version; a selected FP9 profile cannot decode Vector markers.
