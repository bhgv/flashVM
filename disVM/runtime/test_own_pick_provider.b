# Copyright (c) 2026 bhgv
# EN: Observe a tagged object through its base and concrete interfaces.
# RU: Проверить размеченный объект через основной и конкретный типы.
implement OwnPick;
include "test_own_pick.m";


# EN: Select the actual tag once, narrow the branch payload and return copied text.
# RU: Выбрать тег, уточнить тип полезной нагрузки и вернуть строку.
describe(message: ref Message): string
{
    pick retained := message {
    Text or Note =>
        if (retained.source != byte 7) {
            raise "common byte";
        }
        return retained.text;
    Count =>
        return string retained.count;
    }
}


# EN: Read a field from a declared concrete variant.
# RU: Прочитать поле объявленного конкретного варианта.
note(message: ref Message.Text): string
{
    return message.text;
}
