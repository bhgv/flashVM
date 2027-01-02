# 3D test assets and independent motion examples

## Penguin (0.3184)

The original emperor penguin uses the offline [implicit rig generator](penguin_rig.py):
10,708 vertices, 21,412 triangles, 16 bones with independent hip/foot and
three-segment flipper chains. Open
`models/emperor-penguin/emperor-penguin-rigged.glb` and select waddle/dive;
or open `emperor-penguin.smd` and attach a matching standalone clip.
The waddle alternates feet and rolls the torso, the dive pitches it while
mirrored fin tips lag the strokes. Both authored clips loop for two seconds,
with linear waddle and cubic embedded dive. In addition to GLB and embedded
glTF, clips are available as SMD, BVH, AMC, MD5Anim, IQE and text DirectX X;
IQE/X also have combined motion files.

The [asset oracle](../../tests/check_rig_assets.py) checks closed topology,
joint hierarchy, mirrored moves and matched clips. To exercise repeated
native import and explicit GC (not interactive timing), after generating the
catalog run the CMake-built test with ModelIO enabled:

```sh
flashvm_tests_model_preview_glb --generated \
  /tmp/flashvm-models/emperor-penguin/emperor-penguin-rigged.glb \
  /tmp/flashvm-models/emperor-penguin/emperor-penguin-rigged.gltf 21412 16
```

The test alternates both input containers eight times in one context. It
imports both motion tables, checks mesh revision and retained bitmap, drops
the returned arrays and forces traced GC; live objects and string storage
must return to the original counts after every round.

## Layout by model

The IDE installation and `generate_rigs.py OUTPUT --high` now put all
viewable examples in one folder per subject, not one folder per format.
The original reference files are copied from source; the generated assets
are still written locally. For example:

```text
models/
  bactrian-camel/
    bactrian-camel.smd
    bactrian-camel-rigged.glb
    bactrian-camel-kneel.md5anim
    bactrian-camel-walk.bvh
  woman/
    woman.smd
    woman-detailed.smd
    woman-high.smd
    woman-high-rigged.glb
    woman-high-wave.amc
  giraffe/
    giraffe.smd
    giraffe-bow.x
  boat/
    boat.obj
    palette.mtl
  planet/
    planet.glb
```

All other clips and formats live next to their mesh. Open a model, then
Motion starts in that model's folder; use the matching file stem for
separate clips. The installed models folder contains no copied generator
scripts or raw authoring data. The generator migrates only exact known
old flat sample names: identical duplicates are removed, missing grouped
files are moved, different versions are retained under the family's
`previous/` without overwriting existing copies. Unknown files and
symbolic links are left alone. Source generators and human provenance
remain in the project source tree.

`python3 ide/tests/check_model_layout.py OUTPUT --high` validates the
grouped example set, relative OBJ materials and legacy migration.


The generator now invokes methods of the independent CAD Object through `fvm_object_call`, without global CAD functions.

**0.3142 · CAD flange.** [cad-flange.obj](cad-flange/cad-flange.obj) is an original text
model built through the public CAD ABI. Six bolt holes, a central bore and
a raised hub; exact volume 262.29157065, 2414 vertices and 2418 triangles
in the Linux x64 mesh. After welding coincident seam points there are 1197
vertices and every edge has two oppositely oriented sides. The OBJ has
smooth normals; exact geometry lives in CAD while constructing it. The simple OBJ viewer still uses flat triangle lighting.

Build `fvm_cad_flange` with `-DFVM_BUILD_OCCT_CAD=ON`, then run with
the absolute module path and OBJ output name:
`./fvm_cad_flange /absolute/sdk/lib/libfvm_cad.so cad-flange.obj`.
The [generator](cad_flange.c) does not link to OCCT directly.
The [mesh check](../../tests/check_cad_asset.py) verifies normal orientation,
closure after welding seams and volume (0.5% tolerance). Open the resulting
OBJ through the IDE shared file dialog. This is a static mechanical part,
not a skeletal model.


## 0.3132 · Shore crab and jumping spider

The [generator](shore_rigs.py) builds two original models. Each has a continuous weighted mesh, eight two-segment legs and two 49-key clips at 24 Hz, including the loop seam. Their alternating support groups follow authored keyframes. There is no foot contact solver.

| Model | Triangles | Joints | Actions |
| --- | ---: | ---: | --- |
| shore-crab | 30,924 | 25 | Sidestep, raise and close pincers, tilt eye stalks |
| jumping-spider | 26,572 | 20 | Walk, lift the front legs, turn the head and wave the palps |

Run `python3 ide/as3/models/generate_rigs.py build/models`. Open shore-crab.smd and attach shore-crab-motions.x, or open jumping-spider-rigged.gltf and use Play. Clip+ switches between walk and defend. GLB and glTF embed linear walking keys and cubic defence keys. [Tests](../../tests/check_rig_assets.py) check closed surfaces, mirrored joints, skin weights and independent motion records. The surface sampler caches axis distances and skips smoothing outside the blend radius.

**0.3131 · [DirectX X](../../tutorials/viewer-motion.md).** The generator also writes Y-up DirectX matrix animations. Use the individual *-walk.x or *-swim.x files, or the two sets in *-motions.x. The [test](../../tests/check_rig_assets.py) compares every matrix against the IQE translation and transformed basis vectors.

## 0.3173 · Bactrian camel

The [original procedural mesh](camel_rig.py) is a single closed connected
surface: 20,580 triangles, 22 bones, two distinct humps, articulated neck,
jaw, ears, knees, feet and tail. The two-second walk uses the lateral
gait; kneel bends the joint chains while lowering and raising the body.
These are keyframed examples, not motion capture or a physical contact solver.
The generator outputs embedded GLB/glTF (LINEAR walk, CUBICSPLINE kneel)
and separate BVH, SMD, AMC, MD5Anim, IQE and DirectX X motions.

Open bactrian-camel-rigged.glb in the viewer, Play, then Clip+; or attach
bactrian-camel-kneel.md5anim to bactrian-camel.smd via Motion.
The [asset test](../../tests/check_rig_assets.py) checks both humps, closed
topology, knee/foot parent links, lateral gait, loop seams and all exports.

## 0.3167 · Giraffe

The [original mesh](giraffe_rig.py) is a single closed connected surface
with 24,520 triangles and 23 bones: four neck segments, independent ears,
a three-link tail and separate knees and hooves. Walk demonstrates a
pacing gait; bow articulates the long neck. Both loop over two seconds;
GLB/glTF uses LINEAR for the first clip and CUBICSPLINE for the second.
The generator also writes independent BVH, SMD, AMC, MD5Anim, IQE and X
motions using the same joint IDs. This is procedural geometry and
keyframed motion, not mocap or a physical ground-contact simulation.

In the viewer open giraffe-rigged.glb, Play and Clip+; alternatively use
giraffe.smd with giraffe-bow.md5anim via Motion.
The [asset test](../../tests/check_rig_assets.py) checks connectivity,
motion correspondence, the neck chain and loop seams.

With ModelIO tests built, exercise native skin and both motion decoders:
`build/modelio_gltf_file_rig_check build/models/giraffe/giraffe-rigged.glb 24520 23`
(adjust the executable path to your build directory).

## 0.3124 · Arthropods

The [source](arthropods.py) builds a continuous surface, a skeleton and two two-second motions per model. The beetle walks with alternating tripods, raising its head and moving its mandibles in defence. The scorpion has eight legs, two-fingered pincers and a six-link tail with an independent sting.

| Name | Triangles | Joints | Keys |
| --- | ---: | ---: | ---: |
| stag-beetle | 30,280 | 16 | 49 |
| scorpion | 35,768 | 30 | 49 |

Run `python3 ide/as3/models/generate_rigs.py build/models` at the repository root. In the paired IDE open stag-beetle-rigged.gltf, press Play and then Clip+. For external clips open scorpion.smd and select scorpion-motions.iqe under Motion. GLB and glTF use LINEAR for walk and CUBICSPLINE for defend. The [test](../../tests/check_rig_assets.py) checks stance counts, opposed gripping angles, surface connectivity and loop seams. These keyframed examples omit ground contact physics.

**0.3123 · [IQE](../../tutorials/viewer-motion.md).** The generator writes both clips into *-motions.iqe and saves each separately. The test compares every sample with MD5Anim and checks the loop seam.

**0.3120 · Reef.** These [original rigs](reef_rigs.py) have closed surfaces. The manta's stroke travels to the outer fin tips with a delay, with independent head lobes and a trailing tail. The hawksbill uses its front flippers for thrust and rear paddles to steer through the dive.

| Name | Triangles | Joints | Clips |
| --- | ---: | ---: | --- |
| manta-ray | 34,128 | 13 | swim, dive |
| hawksbill | 29,232 | 12 | swim, dive |

Run `python3 ide/as3/models/generate_rigs.py build/models` at the repository root. Each rigged GLB now has a JSON glTF counterpart with the same embedded buffer. In a paired IDE with FVM_BUILD_MODELIO=ON, open manta-ray-rigged.gltf and use Play and Clip+. Swim uses linear keys and dive uses cubic splines. An SMD rig can also use its own AMC, BVH, MD5Anim or SMD clips. See [viewer](../../tutorials/viewer-3d.md) and [motion](../../tutorials/viewer-motion.md).

[Acclaim AMC clips](../../tutorials/viewer-motion.md) · [acclaim.py](acclaim.py) · 241 × 120 Hz · 2 s

**0.3108 · Flight.** [Original models](flight_rigs.py) with the head along +Z and mirrored shoulders, elbows, wrists and tips. The bat folds the elbow more on recovery and turns its ears. A slow bank adds asymmetric lift and counter-rotation of the head. [Checks](../../tests/check_rig_assets.py) cover connectivity, winding, left/right signs, distal lag, clip duration and the cubic loop seam.

| Prefix | Triangles | Joints | GLB clips in order |
| --- | ---: | ---: | --- |
| snowy-owl | 25,912 | 17 | flap, bank |
| flying-fox | 22,924 | 19 | flap, bank |

Run `python3 ide/as3/models/generate_rigs.py build/models` from the repository root. Open `snowy-owl-rigged.glb`, press Play and then Clip+ to switch from linear flapping to a cubic turn. To compare external files open `flying-fox.smd` and select `flying-fox-flap.bvh` via Motion. Repeat with `flying-fox-bank.md5anim` or `flying-fox-bank.smd`. Select the matching GLB for both clips from one read. See [viewer controls](../../tutorials/viewer-motion.md).

**0.3097.** In both marine GLBs swim uses LINEAR and dive uses [CUBICSPLINE](../../../common/modelio/doc/modelio_gltf_decode_motion.md). Slopes match across the loop. Separate BVH, MD5Anim and SMD retain their own sampling rates.

**0.3096.** The [marine rigs](marine_rigs.py) face local +Z. The orca beats its flukes about X. The shark moves its tail about Y. Each has a distinct 13-bone hierarchy. Keep clips with the matching rig. Both provide two-second swim and dive loops. Dive combines two beats with a descent and return. Standalone clips are available as BVH, SMD and MD5Anim.

**0.3094.** Use [Play and Clip+](../../tutorials/viewer-motion.md) on `*-rigged.glb` without reopening the file.

[Embedded GLB animation](../../tutorials/viewer-motion.md) · `PREFIX-rigged.glb` · 2 × 49 @ 24 Hz

**0.3085.** All animals have a weighted `PREFIX.smd` and `PREFIX-rigged.glb` with the same joint layout. GLB embeds a small PNG palette. Each triangle samples a single coat color. For the hare, choose `hare-hop.bvh` to see two jumps with coordinated ear, foot and root movement. The [asset test](../../tests/check_rig_assets.py) checks all three motion encodings, skin weights and the loop seam.

The generator also writes two standalone MD5Anim 10 clips per model. Each has 49 samples at 24 Hz, including the repeated endpoint of a two-second loop. Choose a matching `.md5anim` in **Motion…**. To verify all generated clips, closed surfaces and GLB metadata after the command below, run `python3 ide/tests/check_rig_assets.py /tmp/flashvm-models --high`.

Since 0.3067 each generated motion is available in both BVH and animation-only SMD 1. SMD clips use nominal 30 Hz and the exact joint IDs, source scale and hierarchy of each specific model; BVH clips retain their own 25 Hz timing.

[Русский](README.ru.md) · [Viewer motion tutorial](../../tutorials/viewer-motion.md)

The original small `woman.smd`, boat, beacon and brilliant remain available.
The AS3 package installer also runs the following offline generator, using
only source files in this directory and the Python 3 standard library:

```sh
python3 ide/as3/models/generate_rigs.py /tmp/flashvm-models --high
```

| Prefix | Model | Independent clips | Mesh size |
|---|---|---|---|
| woman | Small original human | walk, wave | 497 triangles / 17 bones |
| vietnamese-pot-bellied-pig | Original black, short-legged pot-bellied pig | walk, sniff | 8,940 triangles / 18 bones |
| cow | Original spotted cow | walk, sniff | 9,212 triangles / 18 bones |
| basset-hound | Original tricolor dog with moving ears | walk, sniff | 16,888 triangles / 20 bones |
| red-fox | Original fox with a three-joint tail | walk, sniff | 21,092 triangles / 22 bones |
| orca | Orca with paired tail flukes | swim, dive | 28,392 triangles / 13 bones |
| hammerhead | Hammerhead shark with unequal caudal lobes | swim, dive | 23,028 triangles / 13 bones |
| hare | Original long-eared hare | hop, sniff | 20,552 triangles / 19 bones |
| giraffe | Original giraffe with a four-segment neck | walk, bow | 24,520 triangles / 23 bones |
| bactrian-camel | Original two-humped camel with a jointed jaw and knees | walk, kneel | 20,580 triangles / 22 bones |
| emperor-penguin | Original upright biped with articulated flippers and webbed feet | waddle, dive | 21,412 triangles / 16 bones |
| woman-detailed | CC0 MakeHuman-derived detailed adult female | walk, wave | 27,432 triangles / 17 bones |
| woman-high | Four-way subdivision of detailed mesh for stress testing | walk, wave | 109,728 triangles / 17 bones |

Open the SMD in the IDE 3D viewer, then open a `PREFIX-walk.bvh` or
`PREFIX-wave.bvh`/ `PREFIX-sniff.bvh` through **Motion…** and press **Play**.
All BVH clips are authored 25 Hz and two seconds long. They use the actual
model skeleton and local rotations; the human variants share joint names
and topology. These are synthetic test motions, not recorded mocap.
The 3D viewer animates the SMD geometry with smooth joint weights;
the indexed *source* animal surfaces are closed and connected (one component,
two faces per edge). The human body component is likewise connected and
closed, with separate hair and eye surfaces. The high variant splits each
triangle into four with shared midpoints and blended weights; it measures
triangle throughput without claiming four times the original anatomical detail.

The detailed human comes with three additional generated files:
`PREFIX-atlas.png`, `PREFIX-textured.glb` (static texture preview)
and `PREFIX-rigged.glb` (standard glTF skin, weights, inverse bind matrices,
texture and two embedded clips). Since 0.3083 the viewer accepts both SMD and rigged GLB for animation. It samples one atlas color per GLB triangle. Open the model and attach a separate clip with the same prefix.
The costume is painted onto the mesh, not a fully modeled garment.
The PNG texture is derived from these authored colors and preserved UVs,
not a photographic skin scan. Actual physical-GPU speed depends on the
target device, not on file size or the reported triangle count alone.

Geometry provenance, CC0 rights and upstream revision are in
[human-source/README.md](human-source/README.md); the extraction script is
[import_makehuman.py](import_makehuman.py). No PNG, GLB or other generated
binary resource is committed. Build outputs belong outside Git.

Gallacia Santos (CrimeCraft) is a separate requested compatibility asset.
It is not bundled: redistribution rights and an authorized source file
have not been established. A lawful local export may be tested with
the relevant mesh/skin/texture importer without adding it to Git.
