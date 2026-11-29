// Copyright (c) 2026 bhgv
// EN: Edit direct members of cells between FlashVM and Limbo.
// RU: Изменить непосредственные члены ячеек между FlashVM и Limbo.


// The View compiler builds a native Object with an own name field.
// Компилятор View строит Object с собственным полем name.
SharedConfig: adt {
    name: string;
};

// EN: Use the attached port to send an Array and edit a Limbo-created Object.
// RU: Передать Array и изменить Object, созданный Limbo, через подключённый порт.
function checkNamedMembers(port) {
    var source = [1, 2, 3]; // FlashVM publishes this writable slot.
    var sent = port.send(ref source); // Limbo retains the Array cell independently of the port.
    var sampled = port.recv(); // Limbo has taken its first versioned snapshot.
    source[2] = 31; // Update after Limbo's sample so its first commit must conflict.
    var grown = port.send(source[2]); // Confirm the write before Limbo tries its stale revision.

    var q = port.recv(); // Receive the same Array cell after Limbo edits its first element.
    var outside = q[8]; // A missing slot can be read before the sparse write.
    q[8] = 77; // The shared Array now has length nine, with holes between 2 and 8.
    q["2"] = 99; // A canonical string index addresses the same slot as the number 2.
    var sourced = source[0] + "," + source[2] + "," + source[8] + "," + q.length;
    var before = port.send(sourced); // Both references already read the writes.
    var hole = port.send(outside); // A sparse hole arrives as undefined.
    var copied = port.send(q); // A normal value send delivers a detached snapshot.
    q = [4, 5, 6]; // Root replacement leaves the published Array cell intact.
    var local = port.send(q[2] + "," + source[2]); // Limbo verifies the local root and shared element separately.

    var localConfig = SharedConfig("ready"); // Build an Object in the AS context.
    var publishedConfig = port.send(ref localConfig); // Publish its writable slot.
    var beforeConfig = port.send(localConfig.name); // Read the AS-created Object before rebuilding it in Limbo.
    var readConfig = port.recv(); // Limbo confirms a named update.
    var sawLimbo = port.send(localConfig.name); // Read the same field through the original variable.

    var config = port.recv(); // The Object cell originated in Limbo.
    var oldName = config.name; // Implicit read of the current named field.
    config.name = "FlashVM"; // The existing field is updated on the shared cell.
    config.count = 2; // An ordinary own field can be added.
    var report = port.send(oldName + "," + config.name + "," + config.count); // Signal completion.
}
