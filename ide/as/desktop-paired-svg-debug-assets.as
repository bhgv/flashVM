// Copyright (c) 2026 bhgv
// EN: Serve loaded SWFs and optional symbols from the workspace VFS.
// RU: Передавать загружаемые SWF и карты отладки через VFS рабочего пространства.


// EN: Read one complete bounded file through the editor's VFS worker.
// RU: Прочитать целый файл ограниченного размера в потоке VFS редактора.
asinc function readDesktopMovieAsset(path, limit) {
    var result = "";
    var file = vfs.open(path);
    var parts = [];
    var offset = 0;
    var size = file.len();
    if (size > 0 && size <= limit) {
        var ready = true;
        while (ready && offset < size) {
            var bytes = file.read(Math.min(2048, size - offset));
            ready = !!bytes.length;
            if (ready) {
                var appended = parts.push(vfs.hexBytes(bytes));
                offset = offset + bytes.length;
            }
        }
    }
    var closed = file.close();
    if (offset > 0 && offset == size) {
        result = parts.join("");
    }
    return result;
}


// EN: Retire any outstanding workspace read before closing or replacing the guest.
// RU: Отменить ожидающее чтение перед закрытием или заменой гостя.
cancelDesktopMovieAsset = function(guest) {
    var task = guest.assetTask;
    guest.assetTask = false;
    if (task) {
        var cancelled = task.cancel();
    }
};


// EN: Return one copied result to the original guest if that guest still owns the request.
// RU: Вернуть скопированный ответ гостю, если запрос по-прежнему ему принадлежит.
finishDesktopMovieAsset = function(editor, guest, ticket, image, symbols) {
    guest.assetTask = false;
    if (editor.sceneMovie == guest && !editor.closed) {
        var accepted = guest.assetReply(ticket, image, symbols);
        var awake = _root.wakeDesktopSVGDebug(editor);
    }
};


// EN: Fetch optional symbols independently so a missing SWD leaves the loaded SWF usable.
// RU: Читать необязательные символы отдельно, чтобы отсутствие SWD не мешало загрузке SWF.
pumpDesktopMovieAsset = function(editor, guest) {
    var ticket = guest.assetTicket;
    if (ticket && guest.servedAsset != ticket) {
        guest.servedAsset = ticket;
        var path = guest.assetPath;
        var load = _root.readDesktopMovieAsset(path, 4259840);
        guest.assetTask = load;
        var listened = load.onDone(function(reply) {
            if (editor.sceneMovie == guest && !editor.closed) {
                var image = "";
                if (!reply.status) {
                    image = reply.value || "";
                }
                if (image && path.substr(path.length - 4).toLowerCase() == ".swf") {
                    var pathSWD = path.substr(0, path.length - 4) + ".swd";
                    var symbols = _root.readDesktopMovieAsset(pathSWD, 16777216);
                    guest.assetTask = symbols;
                    var watched = symbols.onDone(function(map) {
                        var body = "";
                        if (!map.status) {
                            body = map.value || "";
                        }
                        var finished = _root.finishDesktopMovieAsset(editor, guest, ticket, image, body);
                    });
                } else {
                    var finished = _root.finishDesktopMovieAsset(editor, guest, ticket, image, "");
                }
            }
        });
    }
};


// EN: Register additional embedded sources by their live selectors before following a stop.
// RU: Зарегистрировать дополнительные встроенные исходники по встреченным номерам до перехода.
acceptDesktopMovieAssetSources = function(editor, guest) {
    var sources = guest.assetSources;
    if (sources && guest.seenAssetSources != sources) {
        guest.seenAssetSources = sources;
        var group = editor.movieSourceGroup;
        var rows = sources.split("\n");
        var at = 0;
        while (at < rows.length) {
            var fields = rows[at].split("\t");
            var entry = fields[0];
            var split = entry.indexOf(" ");
            if (split > 0 && fields[1]) {
                var unit = entry.substring(0, split) * 1;
                var tab = _root.desktopDebugTab(group, unit, fields[1], "as2");
                tab.externalMovie = true;
                editor.movieDebugManifest = editor.movieDebugManifest + "\n" + entry;
            }
            at = at + 1;
        }
        if (group.active) {
            var painted = _root.paintDesktopDebugTabs(group.active);
            var shown = _root.presentDesktopEditor(group.active.pane);
        }
    }
};
