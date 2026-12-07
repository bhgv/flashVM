// Copyright (c) 2026 bhgv
// EN: Check the media volume and native paired encoders.
// RU: Проверить медиа-том и штатные кодеки парной сессии.


// EN: Open media help and exercise a VFS example through the native paired API.
// RU: Открыть мультимедийную справку и выполнить пример VFS в штатной парной сессии.
referenceTestVolumes = function(editor) {
    var entry = _root.desktopCodeBuiltinEntry("as2", "NetStream");
    _root.showDesktopCodeHelp(editor, entry);
    var diagram = !!editor.helpNote.pane.referenceFigure;
    var original = [[70, 87, 83, 8, 18, 0, 0, 0], [8, 0, 0, 12, 1, 0], [64, 0, 0, 0]];
    var compressed = vfs.compressSWF(original);
    var body = vfs.srecordData([0, 255]);
    var hex = vfs.hexBytes(body.bytes());
    var record = vfs.pack("OK");
    return diagram * !(compressed[0][0] - 67) * !hex.indexOf("00ff") * !vfs.unpack(record).indexOf("OK");
};
