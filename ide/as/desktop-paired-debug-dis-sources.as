// Copyright (c) 2026 bhgv
// EN: Register Dis source paths before any breakpoint has fired.
// RU: Добавлять пути исходников Dis ещё до срабатывания первой точки останова.


// EN: Open the first local source, then retain the editor's existing tabs and visits on updates.
// RU: Открыть первый локальный исходник, затем сохранять вкладки и историю при обновлениях.
acceptDesktopDisCatalog = function(watch, rows) {
    var group = watch.sourceGroup;
    if (!group && rows.length > 2) {
        group = _root.makeDesktopDebugTabs(watch, true);
        watch.sourceGroup = group;
    }
    if (group) {
        var index = 1;
        while (index < rows.length) {
            var path = _root.desktopWatchText(rows[index], 512);
            if (path) {
                var tab = _root.desktopDebugTab(group, 0, path, "limbo");
            }
            index = index + 1;
        }
        if (!group.active && group.tabs.length) {
            var opened = _root.visitDesktopDebugTab(group, group.tabs[0], 0, 0, false);
        } else {
            if (group.active) {
                var painted = _root.paintDesktopDebugTabs(group.active);
                var shown = _root.presentDesktopEditor(group.active.pane);
            }
        }
    }
};
