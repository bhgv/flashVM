// Copyright (c) 2026 bhgv
// EN: Verify captions for a library clip and its internal graphics sprite.
// RU: Проверить подписи клипа библиотеки и внутреннего графического спрайта.


// EN: Inspect the tree shown at the first stopped action of the authoring fixture.
// RU: Проверить дерево, показанное при первой остановке в тестовой сцене.
pairedMovieDebugClipNames = function(editor) {
    var tree = editor.movieClipTree;
    var actor = false;
    var art = false;
    var index = 0;
    while (tree && index < tree.rows.length) {
        var row = tree.rows[index];
        var symbol = row.projectSymbol;
        if (symbol && symbol[0] == "Clip" && symbol[1] == "Actor") {
            actor = row;
        }
        if (actor && row[1] == actor[0] && symbol && symbol[0] == "Graphics") {
            art = row;
        }
        index = index + 1;
    }
    if (actor && art && actor[0] != art[0]) {
        var parent = _root.desktopMovieClipCaption(actor);
        var child = _root.desktopMovieClipCaption(art);
        if (parent[0] == "#" + actor[0] + " Actor" && child[0] == "#" + art[0] + " Graphics") {
            trace("PASS MovieClip tree distinguishes a library clip from its graphics sprite");
            var checked = _root.pairedMovieDebugGraphics(editor, actor, art);
        }
    }
};


// EN: Toggle the actual sidebar and test projection of a clip through folded graphics.
// RU: Переключить полку и проверить вложенный клип под свёрнутой графикой.
pairedMovieDebugGraphics = function(editor, actor, art) {
    var tree = editor.movieClipTree;
    var note = editor.movieWindow;
    var shelf = note.pane.getInstanceAtDepth(32);
    var initial = !tree.showGraphics && !tree.children["clip:" + actor[0]];
    var toggled = _root.routeDesktopMovieClipTree(note, shelf._x + 6, shelf._y + 28, 0);
    var shown = tree.showGraphics && tree.children["clip:" + actor[0]];
    shelf = note.pane.getInstanceAtDepth(32);
    var toggled = _root.routeDesktopMovieClipTree(note, shelf._x + 6, shelf._y + 28, 0);
    var model = [];
    var nested = ["999", art[0]];
    model.rows = [actor, art, nested];
    model.focus = actor[0];
    model.closed = [];
    model.closed["clip:" + art[0]] = true;
    var projected = _root.desktopMovieClipRows(model);
    if (initial && shown && !tree.showGraphics && projected.length == 2 &&
        projected[1][0][0] == nested[0] && projected[1][1] == 1) {
        trace("PASS Graphics toggle keeps nested MovieClips visible");
    }
};
