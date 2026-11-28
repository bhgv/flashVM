// Copyright (c) 2026 bhgv
// EN: Publish an AS implementation with the retained Limbo declaration.
// RU: Публикация реализации AS с сохранённой декларацией Limbo.


// EN: Publish after playback starts so the peer can walk the new mounted directory.
// RU: Публиковать после запуска SWF, чтобы узел мог открыть новый каталог.
function onEnterFrame() {
    if (!published) {
        var image = vfs.open("/catalogue.dis"); // Read the Limbo declaration from the provider's VFS.
        var info = image.moduleInfo(); // Keep a local snapshot independent of the file.
        var closed = image.close(); // Retire the input fid before publishing.
        if (closed) {
            var method = ("add", "increment"); // Match the Limbo export to this MovieClip's method.
            published = vfs.publishObject("catalogue.dis", _root, info, method);
        }
    }
}
