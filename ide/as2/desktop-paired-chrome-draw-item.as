// Copyright (c) 2026 bhgv
// EN: Present the shelf and popups from copied ActionScript layout.
// RU: Показывать полку и меню по скопированной раскладке ActionScript.

function drawDesktopChromeItem(parent, depth, id, rect, recipe, label, selected) {
    var clip = parent.createEmptyMovieClip("item" + id, depth);
    clip._desktopIdentity = ("00000000" + id.toString(16)).substr(0 - 8);
    var width = rect[2];
    var height = rect[3];
    clip._x = rect[0];
    clip._y = rect[1];
    clip._hitWidth = width;
    clip._hitHeight = height;
    if (recipe) {
        var skin = _root.paintDesktopChromeItem(clip, width, height, recipe, selected);
    }
    if (label) {
        var text = clip.createTextField("label", 1, 4, 2, width - 8, height - 4);
        var format = text.getNewTextFormat();
        format.size = 11;
        format.color = 16185078;
        if (selected) {
            format.color = 2107702;
        }
        var formatted = text.setNewTextFormat(format);
        text.multiline = true;
        text.text = label;
    }
    return clip;
}
