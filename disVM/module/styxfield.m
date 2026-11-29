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


    Group: adt
    {
        fields: array of ref Field; # Owned leaf publications, in projection order.
        message: ref Styxnamed->Message; # Borrowable shape and live leaf references.

        # EN: Withdraw every live leaf before returning. Later close is harmless.
        # RU: Снять все живые поля до возврата. Повторное закрытие допустимо.
        close: fn(group: self ref Group);
    };

    # EN: One temporary shape node, with names chosen by the Limbo compiler.
    # RU: Временный узел формы с именами из компилятора Limbo.
    Projection: adt
    {
        name: string; # Own field name or decimal index in the parent.
        length: int; # -1 for Object, otherwise the held native Array length.
        field: ref Field; # Live scalar leaf; nil identifies a container.
        children: list of ref Projection; # Own shape children in reverse insertion order.
        alias: ref Projection; # Earlier canonical row, if this index shares its native identity.
        id: int; # Assigned graph index, or -1 before numbering.
        nullslot: int; # A nil record array element encoded as null.
        literal: string; # Snapshot of the exact native pick label.
        tablekind: int; # Table row even under an ordinary Object parent.
    };

    # EN: One private build arena passed to compiler-generated row callbacks.
    # RU: Общее хранилище для сгенерированных обработчиков строк.
    Rowbuild: adt
    {
        group: ref Group; # Owns every installed publication for rollback.
        used: int; # Number of installed live leaves.
        rows: int; # Number of captured record-array positions.
        writable: int; # Mode inherited by every nested leaf.
        adapter: Styxfield; # Self link shared by nested expansions in this group.
    };

    # EN: The hosted compiler supplies the accessor lists and the exact tag selector for a root pick.
    # RU: Хостовый компилятор строит списки аксессоров и селектор точного тега для корневого pick.
    publishrecord: fn[T](prefix: string, writable: int, owner: T,
        ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
        bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
        strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
        records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
        choose: ref fn(owner: T): (int, string)): ref Group;

    # EN: Publish an array of ref ADT, selecting the active case separately for each native row.
    # RU: Опубликовать массив ref ADT, выбирая активный вариант отдельно для каждой нативной записи.
    publishrecords: fn[T](prefix: string, writable: int, items: array of T,
        ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
        bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
        strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
        records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
        choose: ref fn(owner: T): (int, string)): ref Group;

    # EN: Enter one captured record array from a compiler-generated callback.
    # RU: Войти в захваченный массив записей из сгенерированного обработчика.
    appendrows: fn[T](build: ref Rowbuild, branch: ref Projection, prefix: string,
        input: (int, array of T),
        ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
        bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
        strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
        records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
        choose: ref fn(owner: T): (int, string));

    # EN: Compiler entry for a captured inline array inside an existing group.
    # RU: Вход компилятора для захваченного массива встроенных записей в существующей группе.
    appendinline: fn[A, T](build: ref Rowbuild, branch: ref Projection, prefix: string,
        input: (int, A), extent: ref fn(items: A): int, slot: ref fn(items: A, index: int): T,
        ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
        bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
        strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
        records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
        choose: ref fn(owner: T): (int, string));

    # EN: Compiler entry for a root array of inline records.
    # RU: Вход компилятора для корневого массива встроенных записей.
    publishinline: fn[A, T](prefix: string, writable: int, items: A,
        extent: ref fn(items: A): int, slot: ref fn(items: A, index: int): T,
        ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
        bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
        strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
        records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
        choose: ref fn(owner: T): (int, string)): ref Group;

    # EN: Bind one captured tagged reference using the generated layout.
    # RU: Связать одну захваченную ссылку с тегом через сгенерированную раскладку.
    appendrow: fn[T](build: ref Rowbuild, branch: ref Projection, prefix: string,
        input: (int, T),
        ints: list of (int, string, ref fn(owner: T, operation, value: int): (int, int)),
        bigs: list of (int, string, ref fn(owner: T, operation: int, value: big): (int, big)),
        strings: list of (int, string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (int, string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (int, string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (int, string, ref fn(owner: T): (int, array of string)),
        records: list of (int, string, ref fn(owner: T, adapter: Styxfield, build: ref Rowbuild, branch: ref Projection, prefix: string)),
        choose: ref fn(owner: T): (int, string));

    # EN: Publish each index of the supplied native array with its original storage.
    # RU: Опубликовать каждый индекс массива с захватом исходного хранилища.
    publishints: fn(prefix: string, writable: int, items: array of int): ref Group;
    publishbigs: fn(prefix: string, writable: int, items: array of big): ref Group;
    publishstrings: fn(prefix: string, writable: int, items: array of string): ref Group;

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
