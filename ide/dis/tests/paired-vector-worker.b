# Copyright (c) 2026 bhgv
# EN: Supply consecutive fragmented vector scenes through the stock Dis launcher.
# RU: Передать последовательные фрагментированные снимки через штатный запуск Dis.
implement DesktopIDE;

include "sys.m";
include "desktop.m";
include "unibus.m";
include "uibridge.m";
include "idedesktop.m";
include "idebulk.m";

# EN: Encode one view message using the same codec as the desktop.
# RU: Кодировать один элемент снимка тем же кодеком, что в desktop.
frame(codec: Uibridge, output: chan of array of byte, kind, ticket, first, second: int, text: string)
{
    (ok, wire) := codec->encode(ref Uibridge->Message(codec->View, 0, kind, ticket, first, second, text));
    if (!ok) {
        raise "encode vector worker fixture";
    }
    output <-= wire;
}

# EN: The desktop module is loaded by the real launcher in an isolated package.
# RU: Штатный загрузчик открывает модуль из изолированного тестового пакета.
init()
{
    initpaired();
}

# EN: Send two panes with cubics and a mirror, then await the committed view.
# RU: Передать две панели с кривыми и зеркало, затем дождаться публикации.
initpaired()
{
    sys := load Sys Sys->PATH;
    host := load Unibus Unibus->PATH;
    codec := load Uibridge Uibridge->PATH;
    bulk := load Idebulk Idebulk->PATH;
    input := chan of array of byte;
    output := chan of array of byte;
    if (host->attach(input, output) != 0) {
        raise "attach vector worker fixture";
    }
    item := "00000001000000640000006400000178000001c200000001ffffffff00000000ffffffff";
    right := "00000001000002000000006400000178000001c200000001ffffffff00000000ffffffff";
    mirror := "000000010000006400000004000001780000004000000001ffffffff00000002ffffffff";
    geometry := "00020001000000000000000000000000000000000000000000000001";
    geometry += "00e04444000000000000000100000004";
    words := array[] of {0, 60, 80, 0, 0, 0, 0,
        4, 292, 80, 120, 30, 220, 30,
        1, 292, 280, 0, 0, 0, 0,
        3, 60, 80, 0, 0, 0, 0};
    for (i := 0; i < len words; i++) {
        geometry += codec->hexword(words[i]);
    }
    # EN: Alternate new snapshots and identical payloads, including beyond one task pool.
    # RU: Чередовать новые снимки и повторные записи, выходя за размер одного пула задач.
    for (ticket := 1; ticket <= 48; ticket++) {
        frame(codec, output, Idedesktop->BeginView, 0, 960, 640,
              codec->hexword(ticket) + "0000000300000000000000640000000000000000");
        frame(codec, output, Idedesktop->ItemView, ticket, 1, 0, item + "Vector worker A");
        revision := (ticket+1)/2;
        changed := geometry[:8] + codec->hexword(revision) + geometry[16:];
        bulk->publish(codec, output, ticket, 1, revision, array[] of {changed[:161], changed[161:]});
        frame(codec, output, Idedesktop->ItemView, ticket, 2, 0, right + "Vector worker B");
        # EN: Give the second pane its own colour so the pixels identify its mirror.
        # RU: Выделить вторую панель цветом, чтобы по пикселям опознать её зеркало.
        blue := changed[:56] + "002e78d2" + changed[64:];
        bulk->publish(codec, output, ticket, 2, revision, array[] of {blue[:161], blue[161:]});
        frame(codec, output, Idedesktop->ItemView, ticket, 28, 0, mirror + "Vector worker mirror");
        frame(codec, output, Idedesktop->EndView, ticket, 2, 0, "");
    }
    (ok, reply) := codec->decode(<-input);
    if (!ok || reply.code != Unibus->Quit) {
        raise "unexpected vector worker close reply";
    }
    state := sys->open("/rpc/.state", Sys->OREAD);
    bytes := array[4096] of byte;
    if (state == nil) {
        raise sys->sprint("open paired execution counters: %r");
    }
    size := sys->read(state, bytes, len bytes);
    if (size <= 0) {
        raise sys->sprint("read paired execution counters: %r");
    }
    sys->print("%s", string bytes[:size]);
    host->detach();
    sys->print("PASS paired worker scene acknowledged\n");
}
