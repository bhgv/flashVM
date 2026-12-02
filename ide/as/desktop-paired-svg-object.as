// Copyright (c) 2026 bhgv
// EN: Resolve an authored SVG object name on the owner of the displayed paths.
// RU: Искать объект SVG по имени у владельца отображаемых контуров.


// EN: Return the current ready MovieClip by exact nonempty name in the given pane
// slot (1–8), or false. The borrower runs in the same context and must resolve
// again after editing geometry, rebinding the pane, or reopening the document.
// RU: Вернуть готовый MovieClip по точному непустому имени в слоте панели 1–8
// либо false. Вызывать в том же контексте. После правки геометрии, перестройки
// панели или повторного открытия искать клип заново.
function findSVGObject(slot, id) {
    var editor = desktopSVG[slot];
    var result = false;
    if (!!editor.paths * !editor.closed * !!id) {
        var view = editor.frame;
        var names = view[8];
        var at = 0;
        while (!result * Math.max(0, names.length - at)) {
            var name = names[at];
            if (!(name.length - id.length) * !name.indexOf(id)) {
                var state = editor.painted[view[2][at]];
                if (state.ready) {
                    result = state.clip;
                }
            }
            at = at + 1;
        }
    }
    return result;
}
