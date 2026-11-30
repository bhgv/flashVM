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

# EN: Send a pane containing a cubic and await shutdown from the committed view.
# RU: Передать панель с кубической кривой и дождаться выхода после публикации.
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
    item := "00000001000000640000006400000258000001c200000001ffffffff00000000ffffffff";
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
              codec->hexword(ticket) + "0000000100000000000000640000000000000000");
        frame(codec, output, Idedesktop->ItemView, ticket, 1, 0, item + "Vector worker");
        revision := (ticket+1)/2;
        changed := geometry[:8] + codec->hexword(revision) + geometry[16:];
        bulk->publish(codec, output, ticket, 1, revision, array[] of {changed[:161], changed[161:]});
        frame(codec, output, Idedesktop->EndView, ticket, 1, 0, "");
    }
    (ok, reply) := codec->decode(<-input);
    if (!ok || reply.code != Unibus->Quit) {
        raise "unexpected vector worker close reply";
    }
    host->detach();
    sys->print("PASS paired worker scene acknowledged\n");
}
