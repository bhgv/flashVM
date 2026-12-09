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
        }
    }
};
