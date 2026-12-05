# Copyright (c) 2026 bhgv
# EN: Link this image as a library and call its export in the receiving DisVM.
# RU: Подключить образ как библиотеку и вызвать её экспорт в DisVM получателя.
implement RamLibrary;
include "sys.m";
include "ram-library.m";


# EN: Fail if this library is ever started as a program.
# RU: Сообщить об ошибке, если библиотеку запустили как программу.
init()
{
    raise "RAM library was started as a program";
}


# EN: Add offset to a value obtained from a file available only on the receiver.
# RU: Добавить offset к значению из файла, доступного только у получателя.
answer(offset: int): int
{
    sys := load Sys Sys->PATH;
    resource := sys->open("/provider-only.txt", Sys->OREAD);
    value := array[2] of byte;
    if (resource == nil || sys->readn(resource, value, len value) != len value ||
        string value != "40") {
        raise "library is outside its receiving namespace";
    }
    return int string value + offset;
}
