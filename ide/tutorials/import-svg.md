# Open an SVG file for editing

[Русский](import-svg.ru.md) · [All lessons](README.md)

Use a clean vector window. The illustrated example uses a nested group with an affine transform and an arc.

[Example SVG](examples/nested.svg)

![Open an SVG file for editing](images/import-svg.svg)

1. Press **Ctrl+O**, enter the SVG path in the workspace and press **Enter**.
2. Choose **Obj** and select one child path. Move it to check the imported geometry.

Groups become editable paths, arcs become Bézier segments and coordinates snap to the document grid. A file with unsupported contents reports a refusal.
