# BitmapData.setSmdSkin3D

**0.3077.** The [importer](../src/avm2/bitmap_smd_index.hpp) compares bind positions and all active bone/weight pairs in their original order. Hash collisions only reduce reuse. Software rendering keeps an index map when it saves at least a quarter of projections. GPU input still has separate corners with flat normals and colors. On Linux x64, `woman-high` retained 57,031 points for posing 329,184 corners. Both initial viewports matched 0.3076 byte for byte.

[Русский](AVM2_BITMAPDATA_SET_SMD_SKIN_3D.ru.md) · [API](API_INDEX.md) · [setModel3D](AVM2_BITMAPDATA_SET_MODEL_3D.md)

The FlashVM extension for SWF 9+ installs the triangle section of a Valve SMD version 1 reference model directly into the same retained skin used by the skeletal viewer. It avoids per-vertex ActionScript arrays and keeps render meshes in native storage. It does not import an animation-only SMD or create a skeleton.

## Syntax

`setSmdSkin3D(triangles:String, boneCount:Number, offset:Number = 0):*`

- `triangles` contains all lines **after** the `triangles` marker, including the closing `end`. Each triangle has one material token and three vertex rows. LF/CRLF, blank lines, space/tab separators and hash comments are accepted. Decimal numbers use the dot separator. Positions are converted from SMD XYZ to viewer X,Z,−Y; source normals and UVs are validated but not retained by this flat-color renderer.
- `offset` is the zero-based start of the triangle data in UTF-16 units. Pass the original SMD string with the position just after the marker line to avoid a tail copy. Negative, fractional, out-of-range and split-pair offsets return false and preserve the model.
- `boneCount` is an integer 1–64. Every bone ID must be an integer in [0,boneCount). The nine base vertex fields may be followed by a count of zero to four explicit ID/weight pairs. Weights lie in [0,1] and their total must not exceed 1.00001; the base bone receives any residual up to 1.
- The result is a five-number Array `[centerX,centerY,centerZ,radius,faceCount]` in source viewer units, except the face count. The bounding-box center and maximum distance from that center normalize the retained bind mesh to radius 1. Apply the same transform to the skeleton (subtract center only from root translation). The initial mesh is in its bind pose.
- Invalid data (missing closing marker, malformed or incomplete face, zero radius, invalid ID/weight or trailing records) returns false without replacing the old mesh. Native execution and allocation failures propagate. The existing face-index and address-space limits apply; the method adds no file-size or channel-message quota. It operates synchronously on the BitmapData owner. Disposed or deferred targets cannot receive a skin.

Call `solveRig3D` with the matching normalized skeleton and local sample, or `poseModel3D` with one transform per bone. Draw or present with the usual camera. No raw pointer or input reference is retained. The renderer uses GLES3 when its existing target and capability checks allow it; the same snapshot works on the native reference rasterizer.

The IDE validates the SMD header and skeleton in AS3, then passes the original source and offset for ordinary LF/CRLF markers; other marker whitespace retains the original AS reader. It can still copy the original source. External texture decoding, indexed weighted GLB skins, and transparent large-file transport are separate tasks.

[Implementation](../src/avm2/bitmap_smd.inc) · [IDE integration](../../ide/as3/RigMesh3D.as3) · [Tests](../../ide/tests/check_rig3d.py)
