# Copyright (c) 2026 bhgv
# EN: Check typed calls between the native runtime and Coco/R-built IDE modules.
# RU: Проверить типизированные вызовы нативной среды и модулей IDE из Coco/R.
implement Check;
include "sys.m";
include "idetabview.m";
include "idethumbnails.m";
include "idevectorlabels.m";

include "idedeskclip.m";

Check: module {
    init: fn(); # Enter the native interpreter or JIT without a display.
};


# EN: Round-trip a UTF-8 clipboard value and retire the owner.
# RU: Передать значение буфера обмена UTF-8 и завершить обслуживающий процесс.
clipboard()
{
    clips := load Idedeskclip Idedeskclip->PATH;
    if (clips == nil) {
        raise "load clipboard";
    }
    board := clips->start();
    replies := chan of Idedeskclip->Reply;
    board <-= Idedeskclip->Request(1, Idedeskclip->Put, 0, "π", replies);
    stored := <-replies;
    if (stored.status != Idedeskclip->Ok || stored.text != "π" || stored.bytes != 2 || stored.generation != 1) {
        raise "clipboard data";
    }
    board <-= Idedeskclip->Request(2, Idedeskclip->Shutdown, 1, "", replies);
    stopped := <-replies;
    if (stopped.status != Idedeskclip->Ok || stopped.text != "" || stored.text != "π") {
        raise "clipboard shutdown";
    }
}


SelectionMessage: adt {
    text: string; # Mapped channel payload tested in both compiler outputs.
    data: array of byte; # Mutable byte array shared through the reference.
};


# EN: Check slice stores, case selection and blocking/nonblocking typed alt.
# RU: Проверить запись в срез, выбор case и оба режима типизированного alt.
selections()
{
    message := ref SelectionMessage("abc", array[3] of {* => byte 7});
    message.text[1] = 'Z';
    message.data[1:] = array[] of {byte 4, byte 2};
    for (index := 0; index < len message.data; index++) {
        message.data[index]++;
    }
    if (index != 3 || message.text != "aZc" || message.data[0] != byte 8 ||
        message.data[1] != byte 5 || message.data[2] != byte 3) {
        raise "field, rune or array store";
    }
    queue := chan[1] of ref SelectionMessage;
    alt {
    queue <-= message =>
        break;
    * =>
        raise "ready send lost to wildcard";
    }
    alt {
    received := <-queue =>
        case received.text {
        "aXa" to "aZz" =>
            break;
        * =>
            raise "string case range";
        }
        case 5 {
        2 or 4 to 7 =>
            if (received.data[1] != byte 5) {
                raise "alt received the wrong data";
            }
        * =>
            raise "integer case range";
        }
    }
    alt {
    <-queue =>
        raise "empty channel received data";
    * =>
        break;
    }
    case "fixed" {
    "fixed" =>
        break;
    * =>
        raise "constant case";
    }
    if (len "fixed" != 5) {
        raise "case overwrote a shared literal";
    }
}


# EN: Exercise imported signatures, locals, short circuits, frame maps and Sys formatting.
# RU: Проверить сигнатуры импорта, локальные имена, ветвления, карты кадров и форматирование Sys.
init()
{
    sys := load Sys Sys->PATH;
    tab := load Idetabview Idetabview->PATH;
    cards := load Idethumbnails Idethumbnails->PATH;
    label := load Idevectorlabels Idevectorlabels->PATH;
    if (tab == nil || cards == nil || label == nil) {
        raise sys->sprint("load: %r");
    }
    (x, y, w, h) := tab->body(10, 20, 200, 300);
    if (x != 18 || y != 80 || w != 184 || h != 232 || tab->width(200, 2, 100) != 92 ||
        tab->hit(30, 60, 10, 20, 200, 2, 0, 100) != 1 ||
        tab->hit(122, 60, 10, 20, 200, 2, 0, 100) != 0) {
        raise "tab geometry";
    }
    order := array[] of {-1, 0, 2, 1, 50};
    present := array[] of {1, 1, 0};
    if (cards->step(5, 600) != 136 || cards->slot(order, present, -1) != -1 ||
        cards->slot(order, present, 0) != 1 || cards->slot(order, present, 1) != 3 ||
        cards->slot(order, present, 2) != -1) {
        raise "thumbnail mapping";
    }
    brush := label->state(1, 8, 1);
    line := label->state(4, 12, 0);
    if (brush != "Brush | Shape fill:on | Brush size:8" ||
        line != "Line | Shape fill:off | Stroke:1 | Brush size:12" || label->state(9, 8, 1) != "") {
        raise sys->sprint("labels '%s' '%s'", brush, line);
    }
    input := sys->open("input.txt", Sys->OREAD);
    (status, info) := sys->fstat(input);
    bytes := array[16] of byte;
    if (status != 0 || info.length != big 6 || sys->readn(input, bytes, 6) != 6 ||
        string bytes[1:4] != "bcd" || bytes[15] != byte 0) {
        raise "Sys fstat/read/slice";
    }
    limit := 6;
    if (sys->sprint("%bd %s", info.length, brush[:5]) != "6 Brush" ||
        sys->sprint("%*d", 3, limit) != "  6") {
        raise "Sys format frame";
    }
    clipboard();
    selections();
    sys->print("Coco/R IDE modules OK\n");
}
