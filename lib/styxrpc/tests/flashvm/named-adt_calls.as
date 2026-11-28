// Copyright (c) 2026 bhgv
// EN: Exercise named ADT arguments, graph copy-back and returned objects.
// RU: Проверка именованных аргументов ADT, обратной записи и объектов результата.


// EN: Use the ordinary Object constructor through View's member-call form.
// RU: Вызвать обычный конструктор Object синтаксисом метода из View.
function proveNamed(proxy) {
    var box = _global.Object();
    box.value = "-9223372036854775808";
    var input = vfs.localChannel("i", 1);
    var sent = input.trySend(7);
    var result = proxy.combine(box, input);
    var after = box.value;
    var same = result[0];
    same.value = 43;
    var aliased = box.value;
    var output = result[1];
    var message = output.recv();
    var outputClosed = output.close();

    var empty = "";
    var slots = empty.split("");
    var filled = slots.push("-9223372036854775808");
    var again = input.trySend(7);
    var positional = proxy.combine(slots, input);
    var copied = slots[0];
    var sameArray = positional[0];
    sameArray[0] = 44;
    var sameSlot = slots[0];
    var positionalOutput = positional[1];
    var positionalClosed = positionalOutput.close();
    var inputClosed = input.close();
    return after + "|" + aliased + "|" + message + "|" + sent + "|" + copied + "|" + sameSlot + "|" + again + "|";
}
