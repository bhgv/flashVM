# FRECallObjectMethod

**0.3135 · Instance members.** Inside a synchronous ExtensionContext.call, pass a local AS3 instance derived from Object. Its token reports FRE_TYPE_OBJECT. For example, the [GuestRecord test](../tests/fre_air_record.inc) starts with code equal to 7, calls read(5) and gets 12. Writing 11.9 to code through FRESetObjectProperty stores 11 in the int slot. FREGetObjectProperty reads the result through the value getter. A setter can change the same slot. A throw from either accessor uses the optional thrownException output and leaves the normal output intact.

Only public declarations in the receiver's own ABC domain are resolved. Methods are callable by name, never extracted as fields. The [adapter](../src/capi/fre_guest.inc) excludes static members, dynamic names on instances, display objects, private namespaces and prototype traversal. It shares the caller's execution budget.

**0.3130 · FRE.** [AVM2 errors](FREGETOBJECTPROPERTY.md) expose three read-only fields to native code. Script subclasses and remote handles are outside this profile.

**0.3129 · Synchronous AIR callbacks.** Pass an ordinary object to the extension, for example `ctx.call("bridge", {code:7, read:function(n){return this.code+n;}})`. Inside bridge call `FRECallObjectMethod(argv[0], (const uint8_t *)"read", 1, &five, &out, &thrown)` with a Number token for 5. The result is 12. A bound method retains its original receiver. A direct host call without the matching live AIR frame returns FRE_ILLEGAL_STATE. Only an own data field holding a live ABC function is eligible. Prototype lookup, accessors and watchers are excluded.

The [adapter](../src/capi/fre_guest.inc) hides native handles during execution and shares the original stack and work limits. Native code cannot swallow a VM abort. Success writes only the requested result, with a null token for undefined. A script throw sets only the optional exception slot and returns FRE_ACTIONSCRIPT_ERROR when the value can be represented. An unsupported value requested as a token returns FRE_TYPE_MISMATCH. Omitting the slot discards the value. Writes already made by the script persist. [Executable tests](../tests/fre_air_guest.inc) include repeated calls, a retained string with embedded NUL, collection, and instruction exhaustion.

**Local Matrix (0.3091).** Construct a [Matrix](FRENEWOBJECT.md) and pass its token as the receiver. clone() creates an independent matrix. transformPoint(p) and deltaTransformPoint(p) return fresh Point instances. The latter ignores translation. Supply p as a local Point.

identity(), invert(), concat(m), rotate(angle), scale(sx,sy), translate(dx,dy), createBox(sx,sy[,angle,tx,ty]) and createGradientBox(width,height[,angle,tx,ty]) modify the receiver and return a null token. Angles use radians and omitted arguments default to zero. concat applies m after the current matrix, including self-composition. A singular non-diagonal matrix inverts to identity. Inverting a diagonal zero scale or producing a nonfinite result returns FRE_INVALID_ARGUMENT. Failures preserve the receiver. All six receiver fields must allow writes for mutation. toString and arbitrary dispatch remain unavailable. [Code](../src/capi/fre_matrix_methods.inc) · [Tests](../tests/fre_matrix.inc).

**Local geometry (0.3087).** Create a [Point or Rectangle](FRENEWOBJECT.md) and pass a method name exactly as listed. The adapter verifies its native prototype and captured class. Numbers must be finite. It snapshots both operands before mutation. A watcher, accessor, read-only destination or nonfinite coordinate result prevents the whole write.

| Receiver | Independent object | Boolean | In-place, null result |
|---|---|---|---|
| Point | clone(), add(p), subtract(p) | equals(p) | normalize(length), offset(dx,dy) |
| Rectangle | clone(), intersection(r), union(r) | equals(r), isEmpty(), contains(x,y), containsPoint(p), containsRect(r), intersects(r) | setEmpty(), inflate(dx,dy), inflatePoint(p), offset(dx,dy), offsetPoint(p) |

Here p is a Point and r is a Rectangle. The right and bottom edges are excluded for points. Touching rectangles yield an empty intersection at the origin. Pass the returned rectangle directly to BitmapData.fillRect within the same callback. The [tests](../tests/fre_geometry_methods.inc) cover self-aliasing, collection, exact allocation limits and method substitution. Script methods and toString remain outside this subset.

**ColorTransform.concat** takes one local ColorTransform token and returns a null token. Both sets of channels are read before any write, even for self-concatenation. For each channel the receiver gets `offset + multiplier * otherOffset` and `multiplier * otherMultiplier`. The method requires the original native prototype. Unrelated methods such as toString remain unavailable. This C fragment runs within an active owner callback with a valid bitmap and rectangle. It sets the RGB color while retaining alpha.

```c
#include "flashvm/fre_values.h"

static FREResult paint(FREObject bitmap, FREObject rectangle)
{
    FREObject args[2], rgb;
    FREResult r;
    args[0] = rectangle;
    r = FRENewObject((const uint8_t *)"ColorTransform", 0, 0, &args[1], 0);
    if (r == FRE_OK)
        r = FRENewObjectFromUint32(0x123456U, &rgb);
    if (r == FRE_OK)
        r = FRESetObjectProperty(args[1], (const uint8_t *)"color", rgb, 0);
    if (r != FRE_OK)
        return r;
    return FRECallObjectMethod(bitmap, (const uint8_t *)"colorTransform", 2, args, 0, 0);
}
```

[Русский](FRECALLOBJECTMETHOD.ru.md) · [FRE adapter](FRE_ADAPTER.md) · [Constructor](FRENEWOBJECT.md) · [Native properties](FREGETOBJECTPROPERTY.md)

The FlashVM FRE source adapter provides a deliberately restricted method dispatcher from the current owner-local FRE callback. It does not execute guest code.

```c
#include "flashvm/fre_values.h"

FREResult FRECallObjectMethod(FREObject object, const uint8_t *methodName,
    uint32_t argc, FREObject argv[], FREObject *result,
    FREObject *thrownException);
```

Link with `flashvm`. A ByteArray target must be a complete native ByteArray in the current live owner, not shared, subscribed as domainMemory, or a partial URLStream buffer. The case-sensitive UTF-8 method name is NUL-terminated (1–1024 bytes excluding NUL). Alternate own descriptors, prototypes or metatables are not dispatched.

## Vector

[FRENewObject](FRENEWOBJECT.md#vector) constructs a typed vector. A callback can also accept an existing owner-local AVM2 vector. Tokens expire on callback return.

| Call | Result |
| --- | --- |
| slice([start[,end]]) | New vector of the same type. Start is inclusive and end exclusive. Negative offsets count from the end. No arguments copies the entire vector |
| concat(...vectors) | New vector of the same type. The original elements are followed by the arguments in AIR order. Every input must have the exact receiver specialization |
| push(...values), unshift(...values) | Append or prepend numbers in argument order and return the new length |
| pop(), shift() | Remove and return the last or first number. Return zero for an empty vector |
| reverse() | Reverse the contents and return a token for the same vector. Allowed when fixed is true |

Copies are variable-length with independent cells. Object references in these cells remain shared. Slice endpoints must be Numbers. In-place sequence methods support int, uint and Number. On a fixed vector push, unshift, pop and shift return FRE_READ_ONLY. Arguments and budget are checked before mutation. On failure the output token remains unchanged.

For an xyz vector holding one coordinate triple, the following call creates two consecutive copies of that triple.

```c
FREObject pair;
FREResult result = FRECallObjectMethod(xyz, (const uint8_t *)"concat", 1, &xyz, &pair, 0);
```

[Implementation](../src/capi/fre_vector_methods.inc) · [Budget tests](../tests/fre_method_sequences.inc)

## Matrix3D

[FRENewObject](FRENEWOBJECT.md) creates an independent matrix. Extensions can also use an existing native matrix from the active owner. A matrix bound to a MovieClip updates through the [scene transaction](../src/capi/scene3d_clip_binding.cpp). A failed update preserves both the spatial pose and the affine transform.

| Method | Effect or result |
| --- | --- |
| clone() | Independent detached matrix |
| identity(), transpose() | Reset or transpose in place |
| invert() | Boolean. A singular matrix stays unchanged on false |
| append(m), prepend(m) | Apply Matrix3D after or before this transform |
| appendScale(x,y,z), prependScale(x,y,z) | Three finite nonzero factors |
| appendTranslation(x,y,z), prependTranslation(x,y,z) | Translation in output or object space |
| appendRotation(degrees,axis[,pivot]), prependRotation(degrees,axis[,pivot]) | Angle in degrees, Vector3D axis and optional pivot |
| transformVector(v), deltaTransformVector(v) | New Vector3D for a point or displacement without translation |
| transformVectors(input,output) | Two Vector.&lt;Number&gt; values. Transform complete xyz triples. In-place input is allowed. A short variable-length output grows |
| interpolateTo(m,t) | Interpolate translation and orientation as in AVM2 |
| decompose([style]) | Fresh Vector.&lt;Vector3D&gt; of translation, rotation and scale |
| recompose(parts[,style]) | Boolean. A short vector or null among the first three entries returns false without an update |

Rotation styles are eulerAngles (default), axisAngle and quaternion. An invalid style, zero scale factor or invalid quaternion returns FRE_INVALID_ARGUMENT. Type mismatches return FRE_TYPE_MISMATCH. Void methods return a null token. Example using callback-local matrix m and point p

~~~c
FREObject point;
FREResult status = FRECallObjectMethod(m, (const uint8_t *)"transformVector", 1, &p, &point, 0);
~~~

See the [adapter tests](../tests/fre_method_matrix3d.inc) and [implementation](../src/capi/fre_matrix3d.inc).

## Vector3D

[FRENewObject](FRENEWOBJECT.md) creates flash.geom.Vector3D. An FRE callback may also receive the owner's native AVM2 vector. Tokens expire at callback exit. Addition and subtraction produce w=0, cross products produce w=1 and in-place operations preserve w. Dot products and lengths use x, y and z.

| Call | Result |
| --- | --- |
| clone(), add(v), subtract(v), crossProduct(v) | Independent Vector3D |
| dotProduct(v) | Number |
| equals(v[, allFour]), nearEquals(v, tolerance[, allFour]) | Boolean. allFour defaults to false |
| normalize() | Original length. A nonzero vector becomes a unit vector |
| incrementBy(v), decrementBy(v), negate(), scaleBy(factor), project() | In-place update with a null token |

Scale and tolerance require finite Numbers. The flag must be Boolean. project() divides spatial coordinates by w using AVM2 rules, including division by zero. Computation uses a copy. A failed result reservation leaves the input to normalize() unchanged. Compute a normal from edge vectors a and b as follows

~~~c
FREObject normal, length;
FREResult status = FRECallObjectMethod(a, (const uint8_t *)"crossProduct", 1, &b, &normal, 0);
if (status == FRE_OK) {
    status = FRECallObjectMethod(normal, (const uint8_t *)"normalize", 0, 0, &length, 0);
}
~~~

See the [adapter tests](../tests/fre_method_spatial.inc) and [shared evaluator](../src/avm2/vector3d.cpp).

## Date

[FRENewObject](FRENEWOBJECT.md) and readObject() with objectEncoding 0 or 3 return a FRE_TYPE_OBJECT token. getTime() and valueOf() return UTC milliseconds, as does the time property. setTime(ms) replaces the time. For property access use the names below. For UTC append UTC to the property (monthUTC) or insert UTC after get/set (getUTCMonth, setUTCMonth).

| Field | Methods | Max setter arguments |
|---|---|---:|
| fullYear | getFullYear, setFullYear | 3 |
| month | getMonth, setMonth | 2 |
| date | getDate, setDate | 1 |
| hours | getHours, setHours | 4 |
| minutes | getMinutes, setMinutes | 3 |
| seconds | getSeconds, setSeconds | 2 |
| milliseconds | getMilliseconds, setMilliseconds | 1 |
| day | getDay | — |

day, dayUTC and timezoneOffset (getTimezoneOffset) are read-only. time and timezoneOffset have no UTC variants. Setters take Numbers. For instance, setUTCHours(24, 0, 0, 0) returns the timestamp of the next UTC midnight. Failure to allocate the result leaves the old time intact. Dates with custom properties, parsing and string formatting are outside this adapter.

## BitmapData

Use a callback token for a live bitmap in the same context. The [implementation](../src/capi/fre_bitmap_data.cpp) verifies the original native callback before addressing a pixel. Shadowed names give FRE_NO_SUCH_NAME. Disposed images or an active acquisition give FRE_ILLEGAL_STATE. Read dimensions and transparency via [FREGetObjectProperty](FREGETOBJECTPROPERTY.md).

| Method | Arguments and result |
| --- | --- |
| getPixel, getPixel32 | x, y. Return a Number with unsigned RGB24 or ARGB32 |
| setPixel, setPixel32 | x, y, color. Return null. The first preserves alpha and the second replaces it |
| fillRect | Rectangle and ARGB32. Round each edge to the nearest pixel with ties to even. Return null |
| [colorTransform](../src/capi/fre_bitmap_color.inc) | Rectangle and native ColorTransform. Returns null. AVM2 clips the region, rounds ties to even and handles alpha. Pixel work is charged before the first write |
| copyPixels | Source BitmapData, source Rectangle and destination Point. Optional alpha BitmapData, mask origin Point and Boolean mergeAlpha follow. Return null |
| copyChannel | Source BitmapData, source Rectangle, destination Point and two uint selectors for source and destination. Return null |
| merge | Source BitmapData, source Rectangle, destination Point and four uint weights in RGBA order. Return null |
| getColorBoundsRect | uint mask, uint color and optional Boolean findColor. Return an independent Rectangle |
| getPixels | Rectangle. Return an independent ByteArray positioned at the end |
| setPixels | Rectangle and ByteArray. Read at the current position and return null |
| threshold | BitmapData, source Rectangle, destination Point, operator string and uint threshold. Optional uint color, uint mask and Boolean copySource. Return the number of matches |
| pixelDissolve | BitmapData source, Rectangle, Point, optional int seed, int count and uint fillColor. Return the next seed. |
| perlinNoise | Number baseX and baseY, uint octaves, int seed, Boolean stitch and fractalNoise. Optional uint channels, Boolean grayscale and Array offsets. Return null. |
| noise | Signed int seed, optional uint low, high, channel mask and Boolean grayscale. Return null. |
| paletteMap | Source BitmapData, Rectangle, destination Point and up to four optional Arrays in RGBA order. Return null. |
| hitTest | Origin Point, uint alpha threshold, Point, Rectangle or BitmapData operand, optional second origin and uint threshold. Return Boolean. |
| compare | One live BitmapData. Return 0 for equality, −3 for width mismatch, −4 for height mismatch, otherwise a transparent difference bitmap. |
| clone | No arguments. Return an independent BitmapData with its own pixels and retained geometry |
| scroll | dx, dy. Move the overlapping region, leaving uncovered pixels unchanged. Return null |
| draw | Live BitmapData and optional Matrix, ColorTransform, blend string, Rectangle and Boolean smoothing. Return null |
| floodFill | x, y, color. Replace the four-connected region of the original color. Return null |

[draw](../src/capi/fre_bitmap_draw.inc) accepts one to six arguments. A null token at positions 2–5 selects identity, unchanged colors, normal blend and the full target respectively. Smoothing defaults to false. Blend names are case-sensitive. For bitmap sources alpha and erase preserve the destination. Self-drawing is supported. The [shared sampler](../src/standard/bitmap_draw.cpp) finishes reading source pixels before the first write. This call runs no guest getters and accepts no DisplayObject source.

For [pixelDissolve](../src/capi/fre_bitmap_dissolve.inc), pass the returned Number as the next seed and keep the same rectangle and destination. The initial seed and fill default to zero. A missing or zero count selects one thirtieth of the clipped area rounded down. Small regions therefore need an explicit positive count to advance. Negative counts return FRE_INVALID_ARGUMENT. Using the receiver itself as source fills the selected pixels inside the source rectangle and ignores the validated destination point. A separate source copies selected pixels after clipping both images. [Script and native callers](../src/standard/bitmap_dissolve.cpp) use the same permutation. [Tests](../tests/fre_bitmap_dissolve.inc) exercise the entire cycle, clipping, token reservation and rollback.

The [perlinNoise adapter](../src/capi/fre_bitmap_perlin.inc) reads owned Array cells containing Points. For each octave, omitted entries, holes and nulls represent a zero displacement. Later entries are ignored. The default mask is 7 and grayscale is off. [Shared generation](../src/standard/bitmap_perlin.cpp) samples a single gradient for gray RGB and skips discarded alpha on opaque images. For example, bases 3 and 5, three octaves, seed 1 and both flags false give ARGB 0xff126443 at (1, 0). Applying offset (1, 0) to every octave gives that same value at (0, 0). See the [extension test](../tests/fre_bitmap_perlin.inc).

The [native noise adapter](../src/capi/fre_bitmap_noise.inc) uses the [same generator as AS3](../src/standard/bitmap_ops.cpp). Defaults are 0, 255, RGB (7) and false. Only the low byte of each bound participates. High values below low become low. Grayscale repeats the same sample in RGB. Alpha uses mask bit 8 on a transparent surface. Opaque surfaces skip alpha samples so that the following pixel starts at the same seed position as in script. [Tests](../tests/fre_bitmap_noise.inc) check both sequences, locked pictures and rejection at the last pixel.

[paletteMap](../src/capi/fre_bitmap_palette.inc) reads owned Array cells containing exact unsigned 32-bit numbers. A missing or null table keeps the channel. Holes, undefined and null cells contribute zero. Only the first 256 indices are used. Indexed interceptors are rejected. The [AS3 mapping code](../src/avm2/bitmap_palette.cpp) snapshots the clipped source before writes, adds the four contributions modulo 2³² and respects the alpha policy of the destination.

[hitTest](../src/capi/fre_bitmap_hit.inc) accepts direct Point and Rectangle fields and complete BitmapData objects. The second bitmap requires a Point origin. Its threshold defaults to one. The [AS3 scan](../src/avm2/bitmap_hit.cpp) compares both alphas inclusively. A Point needs at least one unit of alpha even for a zero threshold. No display wrapper or guest getter runs.

The [native compare adapter](../src/capi/fre_bitmap_compare.inc) reads working pixels from two current callback tokens without invoking getters or a guest constructor. Width takes priority over height. [AS3 and FRE](../src/avm2/bitmap_compare.cpp) subtract the second image from the first modulo 256. Changed RGB is opaque, an alpha-only change is white with the difference in alpha and identical pixels are transparent black. The result owns its storage even after the inputs change. Passing no output pointer validates the arguments and discards the read. See the [AS3 example](../examples/actionscript/bitmap_compare/CompareMovie.as) and [FRE tests](../tests/fre_bitmap_compare.inc).

[threshold](../src/capi/fre_bitmap_threshold.inc) accepts exactly one of `<`, `<=`, `>`, `>=`, `==`, `!=`. The [shared algorithm](../src/standard/bitmap_threshold.hpp) masks both unsigned ARGB operands. Defaults are color 0, mask 0xffffffff and unchanged destination pixels for misses. Set copySource to true to copy misses from the source. The adapter checks the work budget and reserves any requested result before writing. See the [adapter tests](../tests/fre_bitmap_threshold.inc) and [AS3 example](../examples/actionscript/bitmap_threshold/ThresholdMovie.as).

[getColorBoundsRect](../src/capi/fre_bitmap_operations.inc) finds the smallest rectangle covering all matching working pixels. The [scan shared with ActionScript](../src/standard/bitmap_ops.cpp) tests `(ARGB & mask) == color` using the entire supplied color. The default findColor is true. Pass false to enclose the nonmatching pixels. An empty result has zero origin and size. For example, mask `0xff000000`, color 0 and false select pixels with nonzero alpha.

The bitmap is unchanged. For a requested result [Rectangle creation](../src/capi/fre_construct.cpp) costs six [FVM_Value](../include/flashvm/value.h#L26) cells from the callback budget. The token lasts until the callback returns and can be returned to ActionScript or passed to fillRect. Omitting the output pointer validates the arguments without scanning or allocating. [FRE and SWF 51 checks](../tests/fre_bitmap_bounds.inc) cover the budget boundary, mask, inversion and last pixel.

The callback holds a GC root for the result of `clone` and may return it to ActionScript. The new bitmap receives working pixels even during a lock. It starts unlocked, without any deferred recording. Omitting the output pointer validates the call and skips allocation.

For `N` pixels, scrolling reserves 4N bytes. Flood filling also checks N/8 bytes rounded up for marks and up to 2N size_t elements during stack growth. These temporary buffers are released on return. A clone accounts for 4N bytes, all retained model arrays and two [FVM_Value](../include/flashvm/value.h#L26) records. An insufficient budget returns FRE_INSUFFICIENT_MEMORY with the original pixels and output arguments unchanged. [Exact limit tests](../tests/fre_bitmap_operations.inc).

Single-pixel and scroll coordinates are exact signed 32-bit Numbers in pixels from the top left. Color is an exact unsigned 32-bit Number. Outside the image reads return zero and writes have no effect. Opaque alpha stays 255. Reads see writes immediately. A locked image defers presentation until unlock. Single-pixel calls avoid a full bitmap allocation. The [SWF 51 test](../tests/fre_bitmap_data.cpp) makes coordinate tokens, writes a color, reads it through a second token for the same bitmap and checks restoration of the original pixel.

Pass [Point and Rectangle](FRENEWOBJECT.md) with direct numeric coordinates in the Int32 range for region methods. Copy coordinates round down. The mask and mask origin accept null. The default origin is (0, 0). Clipping accounts for all three bitmaps. Source alpha is multiplied by mask alpha. A true mergeAlpha or opaque destination selects source-over. Masking or blending when the destination aliases an input needs a snapshot at four bytes per clipped pixel. Plain copies to transparent bitmaps need no snapshot. [Overlap tests](../tests/fre_bitmap_transfer.inc).

Version 0.3023 adds copyChannel and [merge](BITMAP_MERGE.md). Select a single channel per mask, 1 for red, 2 for green, 4 for blue or 8 for alpha. Other masks and writes to opaque alpha have no effect. Each merge weight saturates at 256. Weight 0 preserves the channel, 128 averages rounding down, 256 copies it. Directional traversal preserves overlapping sources without a temporary array. Work is charged before writing.

Version 0.3024 adds ARGB rectangle exchange. Each edge rounds to nearest with ties to even before clipping. getPixels emits big-endian words in row order. Reset position before writing back. setPixels honors the current endian and consumes four bytes per clipped pixel. Supply a complete local buffer with no shared backing or domainMemory subscription. Short input returns FRE_ILLEGAL_STATE without changing the cursor, bitmap or outputs. Direct [AS3 calls](AVM2_BITMAP_TIMER.md) retain their prefix write before EOFError. Empty intersections consume no input. [SWF 51 verification](../tests/fre_bitmap_argb.inc).

## ByteArray

### AMF0 data

Set objectEncoding to 0 with [FRESetObjectProperty](FRESETOBJECTPROPERTY.md). readObject() and writeObject(value) then use the shared [AMF0 codec](../src/standard/shared/sol.hpp) in network order. The native data subset supports Number, Boolean, null, counted UTF-8 strings, ordinary records, arrays and Date values. A record can refer back to its own array or object. A second call starts a new reference table. A null result pointer still consumes a valid record.

For example, write the Number 42 at position zero, set position back to zero and call readObject(). The read returns 42 at position nine. The first byte is the Number marker followed by the eight IEEE bytes. A truncated record, an invalid reference, XML, a typed object or an embedded AMF3 marker gives FRE_ILLEGAL_STATE. An unsupported write such as a ByteArray value gives FRE_TYPE_MISMATCH. The cursor, data and output tokens stay untouched on failure. The frame pays for decoded fields, references, keys, strings and output or for the staged bytes plus growth on write. Budget overflow gives FRE_INSUFFICIENT_MEMORY. The shared per-record limit also applies.

### AMF3 data

With objectEncoding 3, readObject() consumes one record and returns a callback-local token. writeObject(value) writes one record at position and returns a null token. Both use AMF network order independent of endian. The [adapter](../src/capi/fre_amf.inc) calls the same data codec as transport. This includes numbers, Boolean, null, counted strings, ordinary data objects, arrays, Date, supported vectors and ByteArrays. Aliases and cycles within one record are preserved. Returned objects are rooted in the current frame. The FRE token must be representable when a result is requested. An undefined root yields FRE_TYPE_MISMATCH. A null result pointer discards the decoded value. No dynamic property writer, class constructor or externalizable hook runs.

The frame budget covers decoded data, the optional result, staged wire bytes and target growth. An overrun gives FRE_INSUFFICIENT_MEMORY. Truncation, invalid references, unsupported externalizable input and execution limits give FRE_ILLEGAL_STATE. Failed reads leave the previous result, cursor and thrownException intact. A self-write snapshots the previous bytes. [Tests](../tests/fre_method_amf.inc) include an embedded NUL, reference cycles, unsupported hooks and exact memory boundaries.

This example reads and appends a copy of a single record from position zero. It assumes that the record fills the input.

~~~c
static FREResult duplicate(FREObject bytes)
{
    FREObject value;
    FREResult result = FRECallObjectMethod(bytes, (const uint8_t *)"readObject",
        0, 0, &value, 0);
    if (result != FRE_OK)
        return result;
    return FRECallObjectMethod(bytes, (const uint8_t *)"writeObject", 1, &value, 0, 0);
}
~~~

| Methods | Argument / result |
| --- | --- |
| readByte, readShort, readInt | zero arguments; signed Number |
| readUnsignedByte, readUnsignedShort, readUnsignedInt | zero arguments; unsigned Number |
| readBoolean | zero arguments; Boolean (nonzero byte means true) |
| writeByte, writeShort, writeInt | one exact signed 32-bit integral Number; low 8, 16, 32 bits |
| writeUnsignedInt | one exact unsigned 32-bit integral Number |
| writeBoolean | one exact Boolean |
| readFloat, readDouble | no arguments, Number from IEEE 754 binary32 or binary64 |
| writeFloat, writeDouble | one Number rounded to binary32 or stored as binary64 |
| readUTF | no arguments, String with a uint16 byte count on the wire |
| readUTFBytes | one exact uint32 Number giving the byte count, returns String |
| writeUTF, writeUTFBytes | one String, only writeUTF prefixes a uint16 byte count |
| readBytes | destination ByteArray, optional offset and length, null result |
| writeBytes | source ByteArray, optional offset and length, null result |
| compress, uncompress | no arguments for zlib. FP11.4 and later also accept a String naming zlib, deflate or lzma |
| deflate, inflate | FP10 and later, no arguments, raw DEFLATE |
| readMultiByte | exact uint32 byte count and charset name, returns String |
| writeMultiByte | text and charset name, returns null |
| toString | no arguments, returns the full array as text without moving position |

MultiByte uses the [AVM2 charset tables](../src/avm2/charset_tables.inc). For example, `Windows_1251` and `cp1251` select the same encoding. Unknown names select UTF-8. UTF-16BE and UTF-16LE select byte order independently of endian. Embedded NUL is preserved. `toString` detects UTF-8 and UTF-16 BOMs. A returned FRE token must contain valid UTF-8. A failed token allocation or destination growth leaves the cursor and data intact. [Test examples](../tests/fre_method_charset.inc).

Codecs operate on the whole array and return null. Compression sets position to the end and decompression resets it to zero. Empty input preserves position. LZMA uses known-length LZMA-alone framing. Names are case sensitive. An invalid stream or selector gives FRE_INVALID_ARGUMENT. Work or memory failure preserves the input and cursor. The entire candidate buffer must fit the remaining callback budget. Its length is charged on success. [Codec tests](../tests/fre_method_codec.inc).

Offset and length are exact uint32 Numbers, both defaulting to zero. Offset addresses the **argument** and position addresses the **receiver**. Zero length selects the remaining source bytes. `readBytes` reads from the current position into the other array at offset. `writeBytes` reads from the other array at offset into the current position. The receiver advances by the transferred count. When a separate read destination grows, its cursor is clamped to the new length. An empty remainder in `writeBytes` never grows the array. Even an empty `readBytes` range can extend the destination up to offset with zero filling.

Both arrays must be complete and local. Overlapping self-copies preserve the source bytes even across reallocation. Insufficient `readBytes` data gives FRE_ILLEGAL_STATE. A nonzero `writeBytes` length exceeding the source span or a destination end overflowing uint32 gives FRE_INVALID_ARGUMENT. Refusal preserves both arrays and cursors. Destination growth consumes the FRE frame budget.

[AVM2/FRE range calculation](../src/avm2/byte_array_transfer.hpp) · [Overlap-aware transfer](../src/capi/acceleration_c.cpp) · [SWF51 examples and budget boundaries](../tests/fre_method_transfer.inc)

The array byte order applies to numbers and the prefix. Text is UTF-8. Writes include embedded zeros and exclude the FRE terminator. Reads skip an initial UTF-8 BOM, end the visible string at the first zero byte and consume the entire field. Validation runs even when the caller discards the result. A truncated prefix or body gives `FRE_ILLEGAL_STATE`. Malformed visible UTF-8 or a `writeUTF` payload above 65,535 bytes gives `FRE_INVALID_ARGUMENT`. Use `writeUTFBytes` and supply a separate count for longer strings.

[Working examples and byte, cursor and budget checks](../tests/fre_method_fields.inc) run in `flashvm_tests_fre_methods`.

Both endian settings use the existing AVM2 field codec. Writes grow the array within the existing native size/work and callback growth budgets; gaps are zero-filled. Reads check the complete field before advancing the cursor and issue a result token before committing the new position. No coercion takes place. For a non-null result pointer, writes and transfers return a null token; a null result pointer is also permitted for reads. The optional exception output is never written. Refused calls leave result, bytes and cursor unchanged.

| Status | Meaning |
| --- | --- |
| FRE_WRONG_THREAD | No current FRE callback |
| FRE_ILLEGAL_STATE | No live owner, acquired view, shared/subscribed/partial buffer, short read, execution work limit |
| FRE_INVALID_ARGUMENT | Null/invalid name or argument vector, wrong argument count, invalid UTF-8 or oversized writeUTF |
| FRE_INVALID_OBJECT | Unknown current-call token |
| FRE_TYPE_MISMATCH | Wrong target or argument type, invalid integer or byte count |
| FRE_NO_SUCH_NAME | Unsupported or shadowed method |
| FRE_INSUFFICIENT_MEMORY | Size, callback growth/result budget or allocation failure |

A returned token is valid only for the current callback. No new memory limit is introduced. Arbitrary script and inherited dispatch, exception propagation and foreign SDK ABI compatibility are not part of this subset.

[Declaration](../include/flashvm/fre_values.h) · [Implementation](../src/capi/fre_methods.cpp) · [Native descriptor/codec](../src/avm2/byte_array.cpp) · [SWF51 interpreter/JIT and budget tests](../tests/fre_methods.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
