// Copyright (c) 2026 bhgv
// EN: Update complete projections, then carry a mixed nested graph through typed RPC.
// RU: Изменить целые проекции, затем передать вложенный граф через типизированный RPC.


// EN: Write ordinary-looking members while the original values stay in Limbo.
// RU: Записать обычные члены, исходные значения которых хранятся в Limbo.
function onEnterFrame() {
    if (!aggregateDone) {
        var port = vfs.chan("/aggregate-rpc", 0, "legacy");
        var row = port.recv();
        var text = port.recv();
        var ints = port.recv();
        var bigs = port.recv();
        var initial = bigs[0];
        row.count = 29;
        var replacedOffset = row.profile.detail.offset;
        row.profile.detail.offset = 31;
        row.profile.detail.values[1] = "77";
        text[0] = "edited";
        ints[0] = 91;
        bigs[0] = "17";
        var moduleFile = vfs.open("/aggregate-library.dis");
        var module = moduleFile.load();
        var closedFile = moduleFile.close();
        var argument = vfs.localChannel("a[y]", 1);
        var graph = vfs.newTable();
        graph.title = "roundtrip";
        var carrierSample = "carrier seed";
        graph.data = [ref row.total, ref text[1], ref carrierSample];
        graph[2] = 19;
        graph["2"] = "named";
        graph.loop = graph;
        var sent = argument.send(graph, channel.NOWAIT);
        var result = module.turn(argument);
        var echo = result.recv();
        echo.loop.title = "shared";
        var leased = _root.replayCarrier(result);
        var probe = vfs.localChannel("a[y]", 1);
        var probeSent = probe.send([0, 255], channel.SRECORD_DATA);
        var probeFrame = probe.recv(channel.SRECORD);
        var replay = probe.send(probeFrame, channel.SRECORD);
        var probeBody = probe.recv(channel.SRECORD_DATA);
        var probeClosed = probe.close();
        var preserved = echo.title + "/" + echo.data[0] + "/" + echo.data[1] + "/" +
            echo.data[2] + "/" + carrierSample + "/" + leased + "/" + probeFrame.tagId + "/" + probeBody[1];
        var closedArgument = argument.close();
        var closedResult = result.close();
        var relayInput = vfs.localChannel("a[y]", 1);
        var relayName = "forwarded ticket";
        var relaySent = relayInput.send(ref relayName, channel.NOWAIT);
        var relayed = module.relay(relayInput);
        var closedRelayInput = relayInput.close();
        var relayValue = relayed.recv();
        var closedRelayed = relayed.close();
        var byValue = _root.exerciseValueCall(module);
        var unloaded = os.unload(module);
        // EN: Close more unread live-reference messages than the pending registry can hold.
        // RU: Закрыть больше непрочитанных сообщений со ссылками, чем вмещает реестр ожидающих.
        var closedUnread = 0;
        var iteration = 0;
        while (129 - iteration) {
            var abandonedSent = _root.closeUnreadQueue();
            if (abandonedSent) {
                closedUnread = closedUnread + 1;
            }
            iteration = iteration + 1;
        }
        var proof = port.send(row.profile.label + "," + row.count + "," + row.total + "," + text[0] + "," +
            text[1] + "," + ints[0] + "," + bigs[0] + "," + initial + "," + bigs.length + "," +
            replacedOffset + "," + row.profile.detail.values[1] + "," + row.profile.detail.empty.length + "/" +
            preserved + "/" + closedUnread + "/" + relayValue + "/" + byValue);
        var grid = port.recv();
        var board = _root.exerciseRecordGrid(grid);
        var boardProof = port.send(board);
        var closed = port.delete();
        aggregateDone = true;
    }
}
