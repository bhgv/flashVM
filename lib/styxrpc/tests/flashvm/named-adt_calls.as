// Copyright (c) 2026 bhgv
// EN: Exercise named ADT arguments, graph copy-back and returned objects.
// RU: Проверка именованных аргументов ADT, обратной записи и объектов результата.


Box: adt {
    value: big;
};


// EN: Construct the named ref argument from an ADT declaration in AS.
// RU: Построить именованный аргумент ref по декларации ADT в AS.
function proveNamed(proxy) {
    var box = Box("-9223372036854775808");
    var input = vfs.localChannel("i", 1);
    var sent = input.send(7, channel.NOWAIT);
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
    var again = input.send(7, channel.NOWAIT);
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
