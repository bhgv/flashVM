# Copyright (c) 2026 bhgv
# EN: Verify tagged values across both compiler/runtime combinations.
# RU: Проверить размеченные значения между двумя компиляторами и режимами исполнения.
implement OwnPickClient;
include "sys.m";
include "test_own_pick.m";
OwnPickClient: module { init: fn(); }; # Native test entry.


# EN: Check both tag groups, reference widening and a scoped imported type.
# RU: Проверить обе группы тегов, расширение типа ссылки и локальный импорт типа.
init()
{
    sys := load Sys Sys->PATH;
    provider := load OwnPick OwnPick->PATH;
    if (provider == nil) {
        raise "pick signature did not link";
    }
    Message: import provider;
    marked := ref Message.Text(byte 7, "Москва");
    note := ref Message.Note(byte 7, "note");
    count := ref Message.Count(byte 2, 42);
    if (tagof marked != tagof Message.Text || tagof note != tagof Message.Note ||
        provider->note(marked) != "Москва" || provider->describe(marked) != "Москва" ||
        provider->describe(note) != "note" || provider->describe(count) != "42") {
        raise "pick value did not round-trip";
    }
    base: ref Message;
    base = count;
    pick narrowed := base {
    Text or Note =>
        raise "incorrect tag";
    * =>
        if (narrowed.source != byte 2) {
            raise "incorrect wildcard binding";
        }
        break;
    }
    sys->print("Coco/R pick OK\n");
}
