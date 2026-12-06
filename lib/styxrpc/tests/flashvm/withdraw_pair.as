// Copyright (c) 2026 bhgv
// EN: Withdraw published callback files between peer requests and reuse their paths.
// RU: Отзывать опубликованные файлы между запросами участника и переиспользовать пути.


// EN: Publish the original tree once. Make the requested changes after its callback returns.
// RU: Один раз опубликовать исходное дерево. Применить изменения после выхода из колбэка.
function onEnterFrame() {
    if (!withdrawReady) {
        var changed = os.cd("/tools");
        var file = vfs.newNode("/menu/data", "rwx", withdrawOriginal, 1);
        var sibling = vfs.newNode("/menu/keep", "r", withdrawOriginal);
        var branch = vfs.newNode("/gone/deep/value", "r", withdrawOriginal);
        withdrawReady = true;
    }
    if (withdrawArmed) {
        if (!withdrawDone) {
            var directory = os.removeNode("/menu");
            var reserved = vfs.removeNode("/.upload");
            var traversal = vfs.removeNode("/menu/../menu/data");
            var count = 0;
            while (160 - count) {
                var created = vfs.newNode("/scratch/entry", "r", withdrawOriginal);
                var retired = os.removeNode("scratch/entry");
                if (!retired) {
                    invalidWithdrawal = true;
                }
                count = count + 1;
            }
            var removed = os.removeNode("menu/data");
            var repeated = vfs.removeNode("/menu/data");
            var pruned = vfs.removeNode("/gone/deep/value");
            var observed = directory + "|" + reserved + "|" + traversal + "|" + removed + "|" + repeated + "|" + pruned + "|";
            if (!invalidWithdrawal) {
                if (!observed.indexOf("false|false|false|true|false|true|")) {
                    var replacement = vfs.newNode("/menu/data", "rx", withdrawReplacement, 3);
                }
            }
            withdrawDone = true;
        }
    }
}
