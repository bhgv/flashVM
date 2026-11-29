// Copyright (c) 2026 bhgv
// EN: Update complete projections, then carry a mixed nested graph through typed RPC.
// RU: Изменить целые проекции, затем передать вложенный граф через типизированный RPC.

Packet: adt { title: string; data: array of string; };


// EN: Write ordinary-looking members while the original values stay in Limbo.
// RU: Записать обычные члены, исходные значения которых хранятся в Limbo.
function onEnterFrame() {
    if (!aggregateDone) {
        var port = vfs.chan("/aggregate-rpc");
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
        var sender = vfs.refChannel(argument);
        var graph = Packet("roundtrip", [ref row.total, ref text[1]]);
        graph.loop = graph;
        var sent = sender.send(graph, channel.NOWAIT);
        var result = module.turn(argument);
        var refs = vfs.refChannel(result);
        var echo = refs.recv();
        var cycle = refs.recv();
        echo.loop.title = "shared";
        cycle.next.next.label = "cycled";
        var preserved = echo.title + "/" + echo.data[0] + "/" + echo.data[1] + "/" +
            cycle.tag + "/" + cycle.next.tag + "/" + cycle.next.count + "/" + cycle.label;
        var closedArgument = argument.close();
        var closedResult = result.close();
        var unloaded = os.unload(module);
        var proof = port.send(row.profile.label + "," + row.count + "," + row.total + "," + text[0] + "," +
            text[1] + "," + ints[0] + "," + bigs[0] + "," + initial + "," + bigs.length + "," +
            replacedOffset + "," + row.profile.detail.values[1] + "," + row.profile.detail.empty.length + "/" + preserved);
        var closed = port.delete();
        aggregateDone = true;
    }
}
