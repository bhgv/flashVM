// Copyright (c) 2026 bhgv
// EN: Transfer, forward and write through an exact named path descriptor.
// RU: Передать, переслать и записать через точный дескриптор именованного пути.


// EN: Exchange paths over the attached port. Its owner closes the rendezvous.
// RU: Обменяться путями через подключённый порт. Порт закрывает владелец.
function checkNamedPathRefs(port) {
    var refModel = port.recv(); // Attach the root Object before capturing a path.
    var pathSent = port.send(ref refModel.items[port.recv()]); // Limbo supplies the terminal key once.
    var pathFields = port.recv(); // Two independent leases to different positions in the same Array.
    var firstPathRead = port.send(pathFields[0] + "," + pathFields[1]); // Observe Limbo's write through the first lease.
    pathFields[0] = "from Flash"; // Update the original Array.
    pathFields[1] = 77; // Grow it through the path created by Limbo.
    var pathForwarded = port.send(ref pathFields[0]); // Recapture the original path, including its token and keys.
    var pathSnapshots = port.send([pathFields], channel.COPY); // The copy flag snapshots both live fields.
    var mixedPathSent = port.send([73, ref pathFields[0], ref pathFields[1]]); // Send live paths inside a mixed Array from AS.
    var pathAlias = port.recv(); // This root binding holds the same Array position.
    pathAlias = 99; // Drop only the local binding. The Array still contains the shared value.
    var pathProof = port.send(pathAlias + "," + refModel.items[1] + "," + refModel.items[8]);
    var graphPulse = port.recv(); // Limbo replaces position 1 with a copied Array.
    var pathGraph = pathFields[0]; // Resolve the new nested container through its live slot.
    pathGraph[0] = 41; // Writes below a selected container use the same cell revision.
    var pathGraphProof = port.send(refModel.items[1][0]); // Read across the original root link.
}
