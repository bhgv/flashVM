# Copyright (c) 2026 bhgv
# EN: Check native DisVM and FlashVM mixed messages using only Limbo and AS applications.
# RU: Проверка смешанных сообщений штатных DisVM и FlashVM приложениями на Limbo и AS.
implement Client;
include "sys.m";
include "styxintref.m";
include "styxchannel.m";
include "unibus.m";

Client: module { init: fn(); };
sys: Sys; # Ordinary file operations and timer used by the test.
rpc: Styxchannel; # Typed mixed UniBus channels.
Port, Message: import rpc;


include "named_movie_upload.b";


# EN: Send one typed message and poll the same port for its echoed reply.
# RU: Отправить типизированное сообщение и получить ответ на том же порту.
exchange(port: ref Port, value: ref Message): ref Message
{
    if (!port.send(value)) {
        raise "mixed test send should fit";
    }
    for (i := 0; i < 300; ++i) {
        reply := port.recv();
        if (reply != nil) {
            return reply;
        }
        sys->sleep(10);
    }
    raise "mixed test reply timed out";
}


# EN: Compare each reply against its original typed payload, including false and null.
# RU: Сравнить ответы с исходными типизированными данными, включая false и null.
check(port: ref Port)
{
    pick a := exchange(port, ref Message.Integer(-2147483647-1)) {
    Integer =>
        if (a.value != -2147483647-1) {
            raise "mixed Int32 differs";
        }
    * => raise "mixed Int32 kind differs";
    }
    pick b := exchange(port, ref Message.Floating(12.25)) {
    Floating =>
        if (b.value != 12.25) {
            raise "mixed real differs";
        }
    * => raise "mixed real kind differs";
    }
    pick c := exchange(port, ref Message.Text("Привет\0world")) {
    Text =>
        if (c.value != "Привет\0world") {
            raise "mixed text differs";
        }
    * => raise "mixed text kind differs";
    }
    pick d := exchange(port, ref Message.Boolean(0)) {
    Boolean =>
        if (d.value) {
            raise "mixed Boolean differs";
        }
    * => raise "mixed Boolean kind differs";
    }
    pick e := exchange(port, ref Message.Null(0)) {
    Null =>
        if (e.reserved) {
            raise "mixed Null differs";
        }
    * => raise "mixed Null kind differs";
    }
}


# EN: Keep the full scalar payload limit through the shared S-record framing.
# RU: Сохранить полный предел скалярного тела в едином формате S-записи.
check_large_text(port: ref Port)
{
    data := array[16384] of byte;
    for (i := 0; i < len data; ++i) {
        data[i] = byte ('a' + (i & 7));
    }
    text := string data;
    pick reply := exchange(port, ref Message.Text(text)) {
    Text =>
        if (reply.value != text) {
            raise "full-size S-record text changed";
        }
    * => raise "full-size S-record text kind changed";
    }
}


# EN: Send one ready record and verify the default vfs reflects exact frame bytes.
# RU: Отправить готовую запись и проверить точные байты эха штатного vfs.
check_frame(port: ref Port, tag: big)
{
    codec := load Unibus Unibus->PATH;
    body := array[] of {byte 0, byte 255, byte 47};
    wire := codec->srecordpack(tag, body);
    pick packet := exchange(port, ref Message.Framed(wire)) {
    Framed =>
        if (len packet.wire != len wire) {
            raise "default mailbox changed record length";
        }
        for (i := 0; i < len wire; ++i) {
            if (packet.wire[i] != wire[i]) {
                raise "default mailbox changed a complete record";
            }
        }
    * =>
        raise "default mailbox did not preserve an opaque tag";
    }
}


# EN: Ask FlashVM to inspect an Int32 record and echo its unchanged schema and value.
# RU: Запросить просмотр записи Int32 в FlashVM и сверить схему и значение эха.
check_view(port: ref Port)
{
    pick payload := exchange(port, ref Message.Integer(-2147483647-1)) {
    Integer =>
        if (payload.value != -2147483647-1) {
            raise "default mailbox view changed the Int32 value";
        }
    * => raise "default mailbox view changed the Int32 schema";
    }
}


# EN: Verify the service is invisible through the ordinary mount and then use the RPC API.
# RU: Проверить скрытие службы в обычном маунте и обратиться через API RPC.
init()
{
    sys = load Sys Sys->PATH;
    rpc = load Styxchannel Styxchannel->PATH;
    rpc->init();
    (status, metadata) := sys->stat("/peer/.rpc");
    if (status >= 0 || sys->open("/peer/.rpc", Sys->ORDWR) != nil) {
        raise "mixed port visible in the ordinary VFS";
    }
    dir := sys->open("/peer", Sys->OREAD);
    if (dir == nil) {
        raise "ordinary peer root unavailable";
    }
    (entries, names) := sys->dirread(dir);
    if (entries < 0) {
        raise "ordinary peer listing failed";
    }
    for (i := 0; i < entries; ++i) {
        if (names[i].name == ".rpc") {
            raise "mixed port listed in the ordinary VFS";
        }
    }
    dir = nil;
    start("mixed.swf");
    port := rpc->newchan("/.rpc", "/peer");
    refused := 0;
    {
        duplicate := rpc->newchan(".rpc", "/peer");
        duplicate.close();
    } exception {
    "cannot open StyxRPC exchange" => refused = 1;
    }
    if (!refused) {
        raise "mixed mailbox admitted a second peer";
    }
    check_view(port);
    check_view(port);
    check(port);
    check_large_text(port);
    check_frame(port, big 65);
    check_frame(port, big 12);
    port.close();
    port.close();
    port = rpc->newchan(".rpc", "/peer");
    check(port);
    check_frame(port, big 65);
    check_frame(port, big 12);
    port.close();
    sys->print("PASS native mixed RPC paired VMs\n");
}
