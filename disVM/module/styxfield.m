# Copyright (c) 2026 bhgv
# EN: Publish a native Limbo field as a paired typed Styx reference.
# RU: Публиковать поле нативного ADT Limbo как парную типизированную ссылку Styx.

Styxfield: module
{
    PATH: con "styxfield.dis"; # Installed adapter name.
    Get, Set: con iota; # Accessor operation. Set supplies the value to store.

    Field: adt
    {
        stop: chan of int; # Private request to retire publication.
        stopped: chan of int; # Buffered retirement acknowledgement.
        reference: ref Styxmodref->Cell; # Owned exact module reference for this field.

        # EN: Retire this publication and close its own reference.
        # RU: Снять публикацию и закрыть её собственную ссылку.
        close: fn(field: self ref Field);
    };

    # EN: Load the positioned-node and exact module-reference adapters.
    # RU: Загрузить адаптеры позиционных файлов и точных ссылок на экспорт.
    init: fn();

    # EN: Publish one field at an absent absolute .var path. The callback
    # receives the original owner and returns (accepted, current Int32).
    # RU: Опубликовать поле по свободному абсолютному пути .var. Обработчик
    # получает исходного владельца и возвращает (принято, текущее Int32).
    publishint: fn[T](path: string, writable: int, owner: T,
        access: ref fn(owner: T, operation, value: int): (int, int)): ref Field;

    # EN: Publish a captured Int32 field with the chosen path and permission.
    # RU: Опубликовать захваченное поле Int32 с заданным путём и правами.
    publishintref: fn[T](path: string, writable: int,
        captured: (T, ref fn(owner: T, operation, value: int): (int, int))): ref Field;

    # EN: Publish a captured big field or element at the exact paired path.
    # RU: Опубликовать захваченное поле или элемент big по точному парному пути.
    publishbigref: fn[T](path: string, writable: int,
        captured: (T, ref fn(owner: T, operation: int, value: big): (int, big))): ref Field;

    # EN: Publish a captured string field or element at the exact paired path.
    # RU: Опубликовать захваченное строковое поле или элемент по точному парному пути.
    publishstringref: fn[T](path: string, writable: int,
        captured: (T, ref fn(owner: T, operation: int, value: string): (int, string))): ref Field;
};
