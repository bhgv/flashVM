// Copyright (c) 2026 bhgv
// EN: Test anonymous cells, root rebinding and local live Array slots.
// RU: Проверить приватные ячейки, перепривязку и живые элементы локального Array.


// EN: Borrow the attached port and send proof frames. The caller closes the port.
// RU: Использовать подключённый порт для кадров проверки. Порт закрывает вызывающий.
function checkRefBindings(port) {
    // Round-trip an ownerless literal, then replace only its received root binding.
    // Передать литерал как ссылку и заменить только принявшую его переменную.
    var literalSent = port.send(ref [1, 2, 3]);
    var literalView = port.recv();
    var literalRead = port.send(literalView);
    literalView = [4, 5];
    var localReplacement = port.send(literalView);

    // Receiving a second descriptor in the same variable changes its binding.
    // Второй дескриптор заменяет привязку той же переменной.
    var inbox = port.recv();
    inbox = port.recv();
    var newBinding = port.send(ref inbox);
    var newValue = port.send(inbox);
    // Member writes also work when an Array is shared within this VM.
    // В одном контексте запись элемента идёт в исходный Array.
    var local = channel.create("ref", 1);
    var source = [1, 2, 3];
    var localSent = local.send(ref source, channel.NOWAIT);
    var localView = local.recv(channel.NOWAIT);
    localView[2] = 99;
    localView[8] = 77;
    localView = [4, 5, 6];
    var mixed = [17, ref 2, ref "str"]; // Each ref literal owns a different cell.
    var initial = mixed[1] + "," + mixed[2];
    mixed[1] = 31;
    mixed[2] = "new";
    var sentMixed = port.send(mixed);
    var remote = port.recv();
    var changedByLimbo = mixed[2]; // Limbo writes through the shared string slot.
    remote[1] = 42; // Both number positions in the reply alias our original cell.
    mixed[2] = "again";
    remote[3] = "edited"; // Write through a cell created by Limbo.
    var cells = remote[0] + "," + remote[4] + "," + changedByLimbo + "," + remote[2] + "," + mixed[1];
    var localProof = port.send(source[2] + "," + source[8] + "," + localView[2] + "," + mixed[0] + "," + initial + "," + cells);
    var localClosed = local.close();
}
