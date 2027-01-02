# Load motions and switch clips in the 3D viewer

**0.3132.** Try [shore-crab.smd](../as3/models/README.md) with shore-crab-motions.x or jumping-spider-rigged.glb with its own clips. Each Clip+ selection collects before parsing and again after the temporary parser arrays go out of scope. Normal playback and pause do not force a collection.

## 0.3131 · DirectX X text animations

Open cow.smd from the [sample set](../as3/models/README.md). In Motion choose cow-motions.x, then Play. Clip+ switches between walk and sniff without another read. For just one clip use cow-sniff.x. When a GLB or glTF model contains its own clips, Clip+ still selects those clips.

The [reader](../as3/XMotion3D.as3) accepts xof 0302txt or 0303txt, precision 0032 or 0064, an explicit AnimTicksPerSecond from 1 to 1,000,000 and up to 64 AnimationSets. Each set needs one Animation per named joint, in any order, with one [AnimationKey](https://learn.microsoft.com/en-us/windows/win32/direct3d9/animationkey) of type 3 or the type 4 matrix variant. Use local Y-up row-vector matrices in the rig's units and handedness. The translation is in the last row. The viewer converts rotation to a unit quaternion before interpolation. It rejects scale, shear, reflection, projective transforms, duplicate targets, mismatched key times and incomplete sets. Failure preserves the current motion.

Use the same 2–256 increasing integer ticks starting at zero for every joint of one set. Limits are 64 joints, 32,768 joint samples across all sets and 2,097,152 text units. This profile handles separate animation tracks. Binary or compressed X, meshes, Frame hierarchies, sparse tracks and separate scale or quaternion keys require export to the supported profile.

**0.3124.** Open [scorpion.smd](../as3/models/README.md) and attach scorpion-motions.iqe. Press Play and use Clip+ to switch between walking and defence.

## 0.3123 · Inter-Quake Export (.iqe)

Open cow.smd from the [sample set](../as3/models/README.md), choose Motion, select cow-motions.iqe and press Play. Clip+ switches between walking and sniffing without a second file read. The separate cow-sniff.iqe contains just the second clip. Embedded GLB and glTF animations take priority for Clip+. Use the dialog to read the file again through DisVM.

The [reader](../as3/IqeMotion3D.as3) accepts motion text without mesh data. Match the exact joint order, name case and parents. Use single-word names with optional quotes. A complete base pose before the first clip is optional. Give every joint a local translation and pq quaternion in joint order each frame. The viewer converts Z-up coordinates to X,Z,−Y and applies the loaded model scale. It reconstructs a missing w with negative sign. Explicit scales must be unit values. The viewer repeats playback with or without loop.

Example for a single-joint rig

~~~text
# Inter-Quake Export
joint "root" -1
animation "lift"
framerate 2
loop
frame
pq 0 0 0 0 0 0 1
frame
pq 0 0 0.1 0 0 0 1
frame
pq 0 0 0 0 0 0 1
~~~

The profile allows 2,097,152 text units, 4096 per line, up to 64 joints and 64 clips, 2–256 frames per clip and a total of 32,768 joint samples at 1–10,000 Hz. Mesh commands, pm and pa are outside this subset. An incomplete final frame rejects the file and preserves current playback. See the [format description](https://fileformats.org/3d/game-model/iqe/).

**0.3120.** Open hawksbill.smd, choose hawksbill-rigged.gltf under Motion, press Play and then Clip+ to switch from swimming to diving. Use the [generator](../as3/models/README.md) to create the pair. One embedded buffer is supported.

## 0.3109 · Acclaim AMC

Open a rigged SMD or GLB in the paired viewer. Select Motion, choose the matching `*-bank.amc` for the owl or flying fox and press Play. For example, `snowy-owl-rigged.glb` goes with `snowy-owl-bank.amc`. Shift and the mouse wheel step through the 241 keys. Another good starting point is `woman.smd` with `woman-wave.amc`. Generate the files with [generate_rigs.py](../as3/models/generate_rigs.py). No network or sidecar lookup takes place.

The [reader](../as3/AmcMotion3D.as3) accepts one [Acclaim](https://graphics.cs.cmu.edu/nsp/course/cs229/info/ACCLAIMdef.html) channel layout. The active rig supplies the hierarchy and local rest transforms. Use Y up, zero axis offsets, fixed XYZ axes and degree angles. The root row contains TX TY TZ RX RY RZ, with translation relative to the bind pose in model units. Every other joint has RX RY RZ. Names are case sensitive. Frame numbers are consecutive from 1. Only the root uses the reserved name root. Full rows may change order. Blank lines and # comments are ignored.

~~~text
:FULLY-SPECIFIED
:DEGREES
1
root 0 0 0 0 0 0
tip 0 0 0
2
tip 0 0 0
root 1 0 0 0 0 90
~~~

This two-joint example advances the root by one and turns it 90 degrees about Z. AMC has no embedded playback rate here. This viewer uses 120 samples/s. Files with another clock will play at a different speed. Separate ASF axes, partial tracks, alternate DOF orders and radians are outside this profile. A malformed clip leaves the current time and pose untouched. [Tests](../tests/rig3d/DesktopView.as3) check the halfway pose and rejection cases.

Try the [snowy owl and flying fox](../as3/models/README.md). In the second clip the head partially compensates for body roll. Switch Skeleton on to watch the delayed wrist and wingtip rotation. The ears of the flying fox use two additional joints.

**0.3102 · SMD with a separate GLB.** Open `orca.smd`, choose `orca-rigged.glb` with Motion, and press Play. Pause and click Clip+ beside Reset. The status shows 2/2. Press Play again for the dive. During playback Clip+ switches immediately. Motion always reopens the file from VFS. The [paired test](../tests/check_viewer_motion.py) adds `--sample orca --format glb --cycle-external` for one read or `--sample orca --format glb --next-glb` for a fresh read.

The viewer retains a single GLB. An opened skinned GLB model keeps its own embedded clips. For an SMD, a successful replacement by a single animation releases the previous multi-clip snapshot. An incompatible animation leaves the old source available. Closing the window or replacing the mesh releases the snapshot.

Open [orca-rigged.glb or hammerhead-rigged.glb](../as3/models/README.md), press Play, then Clip+ for the dive. For comparison open orca.smd and select orca-dive.md5anim with Motion.

**0.3094 · One file.** Open `woman-high-rigged.glb` in the paired IDE. Press Play for the first clip. Clip+ in the bottom row cycles through the embedded animations. During playback the next clip starts immediately. When paused it shows its first pose. Check the ordinal in the status bar. An unavailable animation leaves the old pose intact.

The viewer retains one Base64 string for the active skinned GLB until closing or successfully replacing the model. Switching still [decodes the clip](../../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.md) but requires no new VFS read. Use Motion to choose an updated file or another animation. After an external animation, Clip+ returns to the first embedded clip. The [test](../tests/check_viewer_motion.py) with `--glb --sample woman-high --embedded --next-glb` stages only the model and checks both clips for pose changes.

**0.3092 · Diagnosing a long wait.** The [paired viewer test](../tests/check_viewer_motion.py) writes the current phase, clip ordinal, elapsed milliseconds and count of viewport changes to the provider trace. The timeout report includes the last checkpoint even when frames stop arriving. Use `--glb --sample woman-high --format glb --next-glb --wait-shot /tmp/flashvm-wait.bmp --wait-ms 10000` with the usual player, movie, font and DisVM arguments. The optional BMP covers the full test window, including chooser messages. Keep its path separate from `--shot` and `--metrics`.

The [SDL probe](../tests/paired-sdl-as3-viewer-motion.c) updates diagnostics on a presented frame after the requested interval in one phase (1–300000 ms, default 10000). It cannot capture new images while presentation is stopped. A later slow phase can overwrite an earlier image. The test deadline and minimum number of changed images are unchanged. During the 0.3091 Linux software runs one interpreter and one JIT attempt exceeded 210 seconds. Unmodified retries completed both clips. The intermittent delay remains under investigation.

**0.3090.** The GLB player preserves pauses before the first key and after a shorter track ends. A STEP translation can stay fixed while the same joint rotates smoothly. The [clock test](../../common/modelio/tests/gltf_motion_test.inc) combines translation keys at 2 and 4 seconds with rotation keys at 1 and 3 seconds.

**0.3088.** Open `hare-rigged.glb`. In **Motion…** choose the same file and press **Play** to see two jumps. Choose the file again through **Motion…** to see the sniffing clip. The next selection wraps to the first clip. The status shows the clip number. You can also open `red-fox.smd` and select motions from `red-fox-rigged.glb`. A failed import keeps the active motion. [Data format](../../flashVM/doc/STYX_TERMINAL_PREVIEW_MOTION_GLB.md).

**0.3085.** Open `red-fox-rigged.glb`, select **Motion… → red-fox-sniff.md5anim → Play** and observe the three tail segments. Try `hare.smd` with `hare-hop.smd`. The latter file contains only the movement. Generate the [examples](../as3/models/README.md) locally.

Open `woman-high-rigged.glb`, then choose **Motion… → woman-high-wave.md5anim → Play**. [GLB skin import](../../flashVM/doc/STYX_TERMINAL_PREVIEW_MODEL_GLB.md).

**Try MD5Anim (0.3080).** Open `basset-hound.smd`, select **Motion…**, choose `basset-hound-walk.md5anim` and press **Play**. Switch to `basset-hound-sniff.md5anim` to watch the neck, tail and both ear joints. For the larger mesh, generate [the stress sample](../as3/models/README.md) with `--high` and pair `woman-high.smd` with `woman-high-wave.md5anim`.

The [MD5Anim reader](../as3/Md5Motion3D.as3) accepts text version 10 with a quoted commandline, hierarchy, bounds, baseframe and sequential frames. It expands flagged translation and quaternion fields over the local base pose and plays at the file's frameRate. Joint order, case-insensitive names, parents, Z-up axes and units must match the SMD model. This imports motion only. A failed import keeps the active clip. See [limits](../../docs/LIMITS.md) and [tests](../tests/rig3d/DesktopView.as3).

**SMD sequence clips (0.3067).** Choose an animation-only `.smd` through **Motion…**, not the ordinary Open Model command. The source must have version 1, nodes and skeleton sections, the same IDs, names (case-insensitive) and parents in the same order, a full time-zero pose, and at least two keys. Subsequent keys may inherit omitted joints. It uses the model’s original Z-up units, not BVH scale retargeting. The reader accepts at most 2 Mi AS3 string units, 64 joints, 256 keys, normalized local translations within radius 100 and no triangles/trailing records. Keys are interpreted as 30Hz. [Decoder](../as3/SmdRig3D.as3) · [Generated models and motion clips](../as3/models/README.md).

[Русский](viewer-motion.ru.md) · [3D viewer](viewer-3d.md) · [Time interpolation](viewer-3d-time.md)

Open an SMD model containing a weighted mesh and a reference pose. Select **Motion…** in the very same VFS file dialog, then select a Biovision Hierarchy motion (`.bvh`, or `.bhv` if its contents really are BVH). Compatible motions replace only the sampled poses: geometry, weight assignments, inverse bind matrices and camera stay in memory. An invalid motion leaves the previous geometry and clip available.

Press **Play** to loop, **Pause** to stop on the current pose, or use Shift+wheel for authored keys and Ctrl+Shift+wheel for fractional time. Reset pose seeks to the first key of the active clip. Moving a bone manually pauses playback. A new model clears the independent clip. Playback uses elapsed milliseconds and skips late frames rather than slowing down the motion. The displayed fps is the measured rate of pose update requests, not a GPU fence measurement. Embedded SMD samples use a nominal 30 samples/s because SMD contains no rate metadata. BVH uses its declared Frame Time in seconds.

## Compatibility

The reader expects a rooted hierarchy, named ROOT/JOINT entries, OFFSET, CHANNELS and optional End Sites, then MOTION, Frames and Frame Time. The channel list determines the order of quaternion composition, including nonstandard Euler orders. It accepts Y-up coordinates and degrees. It matches joint names without regard to case, requires the same parent topology and joint count (in any sibling order), retains the target bind offsets and scales translation channels using the ratio of matched segment lengths. For a one-joint or degenerate skeleton with no nonzero segment pairs, translation scaling is zero. It composes rotations in the target joint's local frame; general retargeting between different bone axes, names or hierarchies is still future work. There is no automatic conversion from a Biped binary .bip: export a compatible BVH clip from the authoring application first.

Current admission: source at most 2,097,152 AS3 string units, 64 joints, 2048 frames and 32,768 joint/pose records per clip; Frame Time 0.0001–10 seconds, input numbers within ±1,000,000 and normalized local translations within radius 100. Duplicate channels/names, malformed hierarchy, trailing samples and mismatched rigs are rejected. The source reader, the binding and native FK/skin pipeline are reused; a clip need not have its own mesh.

[Format background](https://research.cs.wisc.edu/graphics/Courses/cs-838-1999/Jeff/BVH.html) · [Reader](../as3/BvhMotion3D.as3) · [Playback](../as3/ViewerMotion3D.as3) · [Rig checks](../tests/rig3d/DesktopView.as3)
