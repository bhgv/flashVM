// Copyright (c) 2026 bhgv
// EN: Serialize snapshots over one source port, independently of editor input.
// RU: Упорядочивать снимки на одном канале исходников независимо от ввода.


// EN: Encode one nonnegative copied metadata field as eight ASCII hex digits.
// RU: Закодировать скопированное неотрицательное поле восемью цифрами hex.
desktopEditorWord = function(value) {
    var padded = "00000000" + value.toString(16);
    return padded.substr(0 - 8);
};


// EN: Start the next blocking exchange off-owner. Its observer schedules the next.
// RU: Запустить следующий блокирующий обмен в потоке. Наблюдатель запустит очередной.
sendDesktopEditorExchange = function() {
    if (!desktopEditorIO * desktopEditorExchanges.length) {
        var next = desktopEditorExchanges.shift();
        var task = _root.exchangeDesktopSource(next[0], next[1]);
        desktopEditorIO = task;
        var watched = task.onDone(function(result) {
            desktopEditorIO = false;
            var callback = next[2];
            var received = callback(result);
            var more = _root.sendDesktopEditorExchange();
        });
    }
};


// EN: Queue a source load or synchronizing write. Ownership of parts stays
// with this request until launch copies it into the independent transport VM.
// RU: Поставить чтение или синхронизацию в очередь. Части принадлежат запросу
// до копирования в отдельную VM транспорта при запуске.
queueDesktopEditorExchange = function(editor, opcode, parts, anchor, caret, done) {
    var header = opcode + _root.desktopEditorWord(editor.slot) +
        _root.desktopEditorWord(editor.instance) + _root.desktopEditorWord(editor.base) +
        _root.desktopEditorWord(anchor) + _root.desktopEditorWord(caret) + _root.desktopEditorWord(parts.length);
    var queued = desktopEditorExchanges.push([header, parts, done]);
    var started = _root.sendDesktopEditorExchange();
};
