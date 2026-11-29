// Copyright (c) 2026 bhgv
// EN: Access and forward live hybrid tables over the existing named channel.
// RU: Обращаться к живым гибридным таблицам и пересылать ссылки по именованному каналу.


// EN: Borrow the paired port. Exercise root and saved member views, then publish one.
// RU: Заимствовать парный порт. Проверить корень и сохранённые пути, затем опубликовать таблицу.
function checkNamedHybridView(port) {
    var hybridRoot = port.recv(); // Retain the whole hybrid table from Limbo.
    var hybridSaved = hybridRoot.nested; // Keep an independent path through the same lease.
    var hybridRead = port.send(hybridRoot[2] + "," + hybridRoot["2"] + "," + hybridSaved[2] + "," + hybridSaved["2"]);
    hybridRoot[2] = 17; // Replace a numeric slot through the root view.
    hybridRoot["2"] = "Flash"; // Change the separate named field.
    hybridSaved[2] = 23; // Update a numeric slot in the nested hybrid table.
    hybridSaved["2"] = "child"; // Commit a named nested field to the same root cell.
    var hybridWide = 2147483647 + 2147483647; // Largest portable live graph index.
    hybridRoot[hybridWide] = 91;
    hybridRoot["4294967294"] = "wide"; // Distinct name at the same spelling.

    // Store two local aliases. The channel supplies the computed key exactly once.
    var hybridBindings = [ref hybridRoot[port.recv()], ref hybridRoot["2"]];
    hybridBindings[0] = 19; // Write through a locally captured numeric alias.
    var hybridRefs = port.send([ref hybridBindings[0], ref hybridBindings[1], ref hybridSaved[2], ref hybridSaved["2"]]);
    var hybridAliasCopy = port.send([hybridBindings], channel.COPY); // Sample both aliases by value.
    var hybridCopySent = port.send(hybridRoot); // Copy the entire graph, including its cycle.
    var hybridCopy = port.recv(); // Limbo sends the earlier snapshot after updating the live graph.
    var hybridCopyChild = hybridCopy.nested;
    var hybridRetained = hybridRoot; // Keep the live graph view through a second local name.
    hybridRoot = []; // Replace the original AS variable binding.
    hybridSaved[2] = 31; // Its nested view can still write to the original root.
    hybridRetained["2"] = "retained"; // The retained whole view writes to the same cell.
    var hybridCopyValue = hybridCopy[2]; // Retain the numeric value before editing the snapshot.
    var hybridCopyCycle = hybridCopyChild.root; // This path leads back to the copied root.
    hybridCopy[2] = 109;
    var hybridProof = port.send(hybridBindings[0] + "," + hybridSaved["2"] + "," + hybridCopyValue + "," +
        hybridCopyChild["2"] + "," + hybridCopyCycle[2]);

    var hybridOrigin = os.attr("/named-area"); // Use a local native table as an AS-origin value.
    hybridOrigin[2] = 73;
    hybridOrigin["2"] = "AS origin";
    var hybridPublished = port.send(ref hybridOrigin);
    var hybridUpdated = port.recv(); // Wait for Limbo's assignments to the published cell.
    var hybridObserved = hybridOrigin[2] + "," + hybridOrigin["2"];
    hybridOrigin[2] = 83; // Write through the publisher's original binding.
    var hybridOriginProof = port.send(hybridObserved);
}
