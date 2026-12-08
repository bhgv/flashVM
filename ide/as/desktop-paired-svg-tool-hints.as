// Copyright (c) 2026 bhgv
// EN: Show the meaning of an icon without adding text to the toolbar.
// RU: Показывать название значка, не загромождая панель подписями.


// EN: Remove the current hint when leaving a tool or pressing the pointer.
// RU: Удалить подсказку при уходе с инструмента или нажатии.
clearDesktopSVGToolHint = function() {
    var current = desktopSVGToolHint;
    if (current) {
        desktopSVGToolHint = false;
        var removed = current[2].removeMovieClip();
        var shown = _root.presentDesktopEditor(current[0].pane);
    }
};


// EN: Match an icon under the pointer in the displayed pane or its property row.
// RU: Найти значок под указателем в показанном окне или панели свойств.
hoverDesktopSVGToolHint = function(editor, x, y) {
    var button = false;
    var id = 0;
    if (!!editor.pane * !!editor.frame * !editor.closed * !desktopFileDialog * !desktopSVGPropertyOwner *
        !desktopSVGStyleOwner * !desktopMenuOpen) {
        var pane = editor.pane;
        var tools = pane.getInstanceAtDepth(12);
        var id = tools.getChildDepthAtPoint(x, y);
        if (id) {
            button = tools.getInstanceAtDepth(id);
        } else {
            id = _root.desktopSVGPropertyBarHit(editor, x, y);
            if (Math.max(0, id - 95) + !Math.max(0, 24 - id) * !Math.max(0, id - 32)) {
                button = pane.getInstanceAtDepth(14).getInstanceAtDepth(id);
            }
        }
    }
    var old = desktopSVGToolHint;
    var changed = !!button.svgLabel;
    if (old) {
        changed = !button.svgLabel + !!(id - old[1]) + !!(editor.slot - old[0].slot);
    }
    if (changed) {
        var cleared = _root.clearDesktopSVGToolHint();
        if (button.svgLabel) {
            var tip = _root.paintDesktopTooltip(pane, "toolHint", 23, button.svgLabel, x, y);
            desktopSVGToolHint = [editor, id, tip];
            var shown = _root.presentDesktopEditor(pane);
        }
    }
};
