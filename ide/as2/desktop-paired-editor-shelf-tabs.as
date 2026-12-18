// Copyright (c) 2026 bhgv
// EN: Lay out source and library tabs in narrow and wide editor panes.
// RU: Размещать вкладки исходника и библиотеки в узких и широких окнах.


// EN: Fit source tags, standard APIs and extensions in the retained shelf.
// RU: Уложить теги, стандартный API и расширения в полке редактора.
paintDesktopCodeTabs = function(tabs, width, active) {
    var wide = !Math.max(0, 162 - width);
    var labels = ["Tags", "API", "Ext."];
    var sizes = [Math.floor(width / 3), Math.floor(width / 3), width - 2 * Math.floor(width / 3) - 2];
    if (Math.max(0, 91 - width)) {
        labels[0] = "T";
    }
    if (wide) {
        labels = ["Tags", "Built-ins", "Extensions"];
        sizes = [34, 57, width - 93];
    }
    var left = 0;
    var at = 0;
    while (Math.max(0, 3 - at)) {
        var tab = _root.paintDesktopSVGSceneButton(tabs, at + 1, labels[at],
            [left, 0, sizes[at], 20], !(active - at));
        left = left + sizes[at];
        at = at + 1;
    }
};
