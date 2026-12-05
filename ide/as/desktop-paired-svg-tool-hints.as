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
        !desktopSVGStyleOwner * !desktopMenuOpen * !editor.sceneTesting) {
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
            var point = [];
            point.x = x;
            point.y = y;
            var mapped = pane.globalToLocal(point);
            var tip = pane.createEmptyMovieClip("toolHint", 23);
            var width = Math.min(163, 13 + 6 * button.svgLabel.length);
            tip._x = Math.max(0, Math.min(pane._hitWidth - width, point.x + 10));
            tip._y = Math.max(0, Math.min(pane._hitHeight - 21, point.y + 13));
            var background = _root.paintDesktopSVGRect(tip, 0, 0, width, 18, 2437954);
            var caption = tip.createTextField("name", 1, 4, 0, width - 6, 18);
            var format = caption.getNewTextFormat();
            format.size = 10;
            format.color = 16777215;
            var applied = caption.setNewTextFormat(format);
            caption.text = button.svgLabel;
            desktopSVGToolHint = [editor, id, tip];
            var shown = _root.presentDesktopEditor(pane);
        }
    }
};
