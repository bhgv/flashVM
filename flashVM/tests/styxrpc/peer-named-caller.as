// Copyright (c) 2026 bhgv
// EN: Transfer a graph and live AS variables through one paired named service.
// RU: Передать граф и живые переменные AS через одну именованную службу пары.


// EN: Send a detached graph, share a source slot, and update the other peer's slot.
// RU: Отправить независимый граф, разделить свой слот и изменить слот партнёра.
function onEnterFrame() {
    if (!namedDone) {
        var port = vfs.chan("/paired-work");
        var seed = "one,two";
        var graph = seed.split(",");
        var leaf = seed.split(",");
        graph.left = leaf;
        graph.right = leaf;
        graph.self = graph;
        var data = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
        var doubles = 8;
        while (doubles) {
            data = data + data;
            doubles = doubles - 1;
        }
        graph.data = data;
        var graphSent = port.send(graph);

        var counter = 41;
        var refSent = port.send(ref counter);
        var bindings = []; // Keep the received ref in a writable field.
        bindings.alias = port.recv();
        var changed = bindings.alias;
        bindings.alias = 77;
        var sentCounter = port.send(counter);
        bindings.other = port.recv();
        var initialOther = bindings.other;
        var task = thread.runSuspended("editPeerCell", [ref bindings.other, data]);
        var reply = task.join();
        var fromWorker = bindings.other;
        reply[0] = 99;
        var workerText = reply[1];
        reply[1] = "joined";
        var sentOther = port.send(bindings.other);
        var released = port.delete();

        var finish = os.chan("paired-finish");
        var proof = finish.recv();
        var value = counter;
        var live = bindings.other;
        var reserved = os.stat("/.channels");
        var transcript = "[" + proof + "|" + changed + "," + initialOther + "," + value + "," + live + "," + reserved[0] + "]";
        var workerProof = fromWorker + "," + workerText + "," + reply[1] + "," + reply[2] + "," + reply[3].length;
        var fullProof = transcript + workerProof + "]";
        if (!fullProof.indexOf("[16384,77,12,41,77,77,99,99|edited,15,77,99,1]98,worker,joined,15,16384]")) {
            var reported = _root.reportPeerResult();
            namedDone = true;
        }
    }
}
