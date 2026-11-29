// Copyright (c) 2026 bhgv
// EN: Read, update, copy and forward the two typed paths captured in Limbo.
// RU: Прочитать, записать, скопировать и переслать два типизированных пути из Limbo.


// EN: Borrow the paired port and exercise transparent bindings in a mixed Array.
// RU: Заимствовать парный порт и проверить прозрачные привязки в смешанном Array.
function checkNamedTypedPaths(port) {
    var typedEntries = port.recv();
    var typedReadSent = port.send(typedEntries[0] + "," + typedEntries[1]); // Current values of index 2 and name "2".
    typedEntries[0] = 19; // Write to the original numeric slot.
    typedEntries[1] = "updated"; // Write to the original named field.
    var typedForwarded = port.send([ref typedEntries[0], ref typedEntries[1]]); // Keep both paths alive.
    var typedCopySent = port.send([typedEntries], channel.COPY); // Copy the current values of both aliases into an independent graph.
    var typedLocal = port.recv(); // Attach the numeric path as a root alias.
    var typedTick = port.recv(); // Limbo updates both selected values.
    typedLocal = 99; // Replace the local alias binding only.
    var typedProofSent = port.send(typedEntries[0] + "," + typedEntries[1] + "," + typedLocal);
}
