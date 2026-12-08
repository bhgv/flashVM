// Copyright (c) 2026 bhgv
// EN: Serve loaded SWFs and optional symbols from the workspace VFS.
// RU: Передавать загружаемые SWF и карты отладки через VFS рабочего пространства.


// EN: Read one complete SWF and an optional sibling SWD on an existing VFS worker.
// RU: Прочитать целый SWF и соседний SWD в штатном потоке VFS.
asinc function readDesktopMovieAsset(path) {
    var readHex = function(name, limit) {
        var file = vfs.open(name);
        var parts = [];
        var offset = 0;
        var size = 0;
        if (file) {
            size = file.len();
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
        }
        var result = "";
        if (offset > 0 && offset == size) {
            result = parts.join("");
        }
        return result;
    };
    var image = readHex(path, 4259840);
    var symbols = "";
    if (image && path.substr(path.length - 4).toLowerCase() == ".swf") {
        symbols = readHex(path.substr(0, path.length - 4) + ".swd", 16777216);
    }
    return image + "\n" + symbols;
}


// EN: Return one VFS result to the guest that issued its exact copied request.
// RU: Вернуть ответ VFS тому гостю, который передал скопированный запрос.
pumpDesktopMovieAsset = function(editor, guest) {
    var ticket = guest.assetTicket;
    if (ticket && guest.servedAsset != ticket) {
        guest.servedAsset = ticket;
        var load = _root.readDesktopMovieAsset(guest.assetPath);
        var listened = load.onDone(function(reply) {
            if (editor.sceneMovie == guest && !editor.closed) {
                var value = reply.value;
                var split = value.indexOf("\n");
                var image = "";
                var symbols = "";
                if (!reply.status && split >= 0) {
                    image = value.substring(0, split);
                    symbols = value.substr(split + 1);
                }
                var accepted = guest.assetReply(ticket, image, symbols);
                var awake = _root.wakeDesktopSVGDebug(editor);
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
