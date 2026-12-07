// Copyright (c) 2026 bhgv
// EN: Capture clicks for the active SVG property window.
// RU: Захватывать щелчки для активного окна свойств SVG.


// EN: Keep an accepted pointer inside the property modal until it releases.
// RU: Удержать принятый указатель в окне свойств до отпускания.
routeDesktopSVGPropertyPointer = function(kind, code, phase, x, y) {
    var editor = desktopSVGPropertyOwner;
    var handled = false;
    if (editor.closed) {
        desktopSVGPropertyOwner = false;
    }
    if (!!editor.objectIdEdit * !editor.objectIdEdit.inline * !editor.closed) {
        var entry = editor.objectIdEdit;
        var panel = desktopFront.getInstanceAtDepth(21);
        if (!!panel * !(kind - 2) * !(code - 1) * !entry.pending) {
            var hit = panel.getChildDepthAtPoint(x, y);
            if (!(phase - 2)) {
                entry.held = hit;
            }
            if (!(phase - 3)) {
                var held = entry.held;
                entry.held = 0;
                if (!!held * !(held - hit)) {
                    if (!(hit - 72)) {
                        var closed = _root.closeDesktopSVGId(editor);
                    }
                    if (!(hit - 73)) {
                        var submitted = _root.submitDesktopSVGId(editor, entry);
                    }
                    if (!(hit - 70) + !(hit - 71) + !(hit - 74) + !(hit - 75)) {
                        var stepped = _root.stepDesktopSVGProperty(editor, entry, hit);
                    }
                }
            }
        }
        handled = hostInput.accept();
    }
    return handled;
};
