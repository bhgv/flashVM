# BitmapData.drawModel3D

[Русский](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md) · [API](API_INDEX.md) · [setModel3D](AVM2_BITMAPDATA_SET_MODEL_3D.md)

`drawModel3D(camera:Array):Number` renders the retained model uploaded by setModel3D into the receiving BitmapData, using a private perspective camera at z=4. Pass exactly five Numbers:

| Parameter | Units and limits |
| --- | --- |
| yaw, pitch | Degrees, each within ±3600 |
| size | Projected scale, 1–1024 pixels |
| centreX, centreY | Centre in bitmap pixels from top left, each within ±4096 |

The depth test is D24, less-or-equal, with later triangles winning ties. The entire image is replaced; untouched pixels become transparent black (opaque black for opaque BitmapData). Return 1 for reference CPU, 2 for software GLES3, 3 for hardware GLES3, 0 for rejected input or unsupported rendering. Rejection leaves pixels unchanged. The method is synchronous on the owner; allocation and execution-work errors propagate.

AUTO prefers the existing verified hardware GLES3 EGL route. A fixed vertex shader projects the model and computes two-sided flat lighting on the GPU. GLES retains one VBO, linked shader and RGBA8/D24 framebuffer per private device; exact copied corner data detects replacement. The camera update transfers only uniforms. The native CPU preflight estimates clipped bounding boxes under the existing 16777216-sample limit; the result uses one color readback, not a depth readback or a prior framebuffer upload. If the driver or bounded admission fails, the reference mesh path remains usable. The label reports the completed path, not merely a detected driver. The IDE still composites BitmapData on the CPU, and wireframe uses vector Graphics. This is not a GPU-native desktop compositor or a general programmable Stage3D replacement.

```as3
var image:* = new BitmapData(128, 128, true, 0);
image.setModel3D([[-1,-1,0],[1,-1,0],[0,1,0]], [[0,1,2,0xffaa44]]);
trace(image.drawModel3D([0,0,40,64,64]));
trace(image.drawModel3D([30,15,40,64,64]));
```

[Renderer policy](STAGE3D_RUNTIME_RENDERERS.md) · [Host counters](FVM_STAGE3D_MESH_RENDERER_INFO.md) · [GLES implementation](../src/capi/gles/preview.cpp) · [Reference and admission](../src/avm2/bitmap_model.cpp)

[Retained VBO/FBO regression](../tests/graphics_gles_model_preview.cpp) · [Real viewer controls](../tests/avm2_viewer3d.cpp) · [Real rig viewer](../tests/avm2_viewer_rig.cpp).
