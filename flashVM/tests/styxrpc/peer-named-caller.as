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

        var privatePort = new Channel(1);
        var invited = port.send(privatePort.token);
        var shared = [17];
        var accepted = privatePort.send([42, data, ref shared[0]], Channel.NOWAIT);
        var full = privatePort.send(0, Channel.NOWAIT);
        var pendingBefore = privatePort.pending();
        var readyBefore = privatePort.ready();
        var signal = port.send("queued");
        var confirmation = port.recv();
        var privateReply = privatePort.recv();
        privateReply[1] = 81;
        var empty = privatePort.recv(Channel.NOWAIT);
        var pendingAfter = privatePort.pending();
        var closed = privatePort.close();

        var counter = 41;
        var refSent = port.send(ref counter);
        var bindings = []; // Keep the received ref in a writable field.
        bindings.alias = port.recv();
        var changed = bindings.alias;
        bindings.alias = 77;
        var sentCounter = port.send(counter);
        bindings.other = port.recv();
        var initialOther = bindings.other;
        var workerPort = new Channel();
        var task = thread.runSuspended("editPeerCell", [ref bindings.other, data, workerPort.token]);
        var reply = task.join();
        var workerMessage = workerPort.recv();
        var workerClosed = workerPort.close();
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
        var workerProof = fromWorker + "," + workerText + "," + reply[1] + "," + reply[2] + "," + reply[3].length + "," + workerMessage;
        var channelProof = accepted + "," + full + "," + pendingBefore + "," + readyBefore + "," + confirmation + "," + privateReply[0] + "," + shared[0] + "," + empty + "," + pendingAfter;
        var fullProof = transcript + workerProof + "|" + channelProof + "]";
        if (!fullProof.indexOf("[16384,77,12,41,77,77,99,99,81|edited,15,77,99,1]98,worker,joined,15,16384,98|true,false,1,true,42:16384:67,67,81,undefined,0]")) {
            var reported = _root.reportPeerResult();
            namedDone = true;
        }
    }
}
