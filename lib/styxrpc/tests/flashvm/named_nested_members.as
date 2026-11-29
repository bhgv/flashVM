// Copyright (c) 2026 bhgv
// EN: Follow nested paths, preserve same-cell graph links and copy across cells.
// RU: Обходить вложенные пути, сохраняя рёбра внутри ячейки и копируя между ячейками.


// EN: Use the attached port. Both incoming cell leases can outlive the bindings.
// RU: Использовать подключённый порт. Обе входные аренды могут пережить привязки.
function checkNamedNested(port) {
    var nestedRoot = port.recv(); // Limbo publishes an Object whose two fields point to one Array.
    var nestedDonor = port.recv(); // This independent cell will be the source of a copy.
    var nestedSaved = nestedRoot.items; // Keep a path handle, even after the root binding is replaced.
    nestedRoot.items[port.recv()] = 99; // Mix a literal name with an evaluated subscript.
    nestedRoot["alias"][8] = 77; // Grow the same Array through the other edge.
    nestedRoot.items[3] = nestedRoot.alias; // These views address one cell, so the new edge is a cycle.
    var nestedProof = nestedRoot.items[3][2] + "," + nestedSaved[8] + "," + nestedSaved.length;
    var nestedFirst = port.send(nestedProof); // Limbo verifies the live reads.
    var nestedCopied = port.send(nestedSaved); // Send just the Array subtree, including its self-cycle.
    var nestedBundled = port.send([nestedSaved, nestedRoot.alias]); // The copy keeps one object for both paths.
    var nestedChanged = port.recv(); // Limbo has edited an index through its own sampled graph.
    var nestedReadBack = port.send(nestedSaved[0]); // A retained view reads the current peer value.

    nestedRoot.items = nestedDonor; // Assignment from an independent cell copies its current graph.
    nestedDonor[0] = 44; // Only that second cell changes.
    nestedRoot = []; // Replace the local root binding, keeping nestedSaved and the peer lease alive.
    nestedSaved["1"] = 52; // Saved follows the items path and now edits the replacement Array.
    var nestedLast = port.send(nestedSaved[0] + "," + nestedSaved[1] + "," + nestedDonor[0] + "," + nestedRoot.length);
}
