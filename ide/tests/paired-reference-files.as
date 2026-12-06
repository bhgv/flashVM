// Copyright (c) 2026 bhgv
// EN: Verify mounted file operations and their language-specific help.
// RU: Проверить смонтированные файловые операции и их языковую справку.


// EN: Compare the live fs and Styx file results and check both help topics.
// RU: Сравнить результаты файловых вызовов fs и Styx и проверить обе статьи.
referenceTestFiles = function() {
    var file = fs.open("/sample.as2", "r");
    var bytes = file.read(64);
    var retired = file.close();
    var mounted = styxRpc.read("/sample.as2", 0, 64);
    var info = fs.stat("/sample.as2");
    var entry = _root.desktopCodeBuiltinEntry("as2", "styxRpc.read");
    var article = _root.desktopCodeHelpPage("as2", entry, 1);
    var module = _root.desktopCodeBuiltinEntry("limbo", "Sys.write");
    var writer = _root.desktopCodeHelpPage("limbo", module, 1);
    var match = _root.desktopReferenceMatches("as2", 0, "thread", 1);
    var limbo = _root.desktopReferenceMatches("limbo", 0, "worker reference", 1);
    var alias = !!(article.indexOf("[vfs.read](vfs.read.md)") + 1);
    var example = !!(writer.indexOf("sys->write(fd, text, len text)") + 1);
    var status = !mounted[0] * !(bytes.length - mounted[1].length);
    var length = !(info[1] - bytes.length) * !!bytes.length;
    return alias * example * status * length * !match[0][0].indexOf("thread") * !limbo.length;
};
