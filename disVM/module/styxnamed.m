# Copyright (c) 2026 bhgv
# EN: Blocking named StyxRPC channels exposed by the paired DisVM namespace.
# RU: Блокирующие именованные каналы StyxRPC в пространстве парной DisVM.
include "styxvalue.m";
include "styxmodref.m";

Styxnamed: module
{
    PATH: con "styxnamed.dis"; # Compiled portable Limbo implementation.
    Snapshot, Intref, Number, Text, Boolean, Null, Undefined, Cellref, Moduleref, Vector, Structured: con iota+1; # Wire type byte.
    Maxslots: con 8; # Maximum number of queued messages per named port.
    Maxvector: con 64; # Maximum positions in a mixed message.
    NumericKey, TextKey: con iota; # Exact selector kinds for structured slots.
    Authoredgraph: con 12; # Cell-only tag followed by an issuer serial and complete FVMG.
    Authoredprefix: con 9; # Tag and nonzero eight-byte serial.
    Revision: con 8; # Opaque revision byte count.

    Message: adt
    {
        pick {
        Data =>
            val: ref Styxvalue->Value; # Scalar or graph by value.
        Shared =>
            cell: ref Cell; # Attached live lease.
        Intrefdata =>
            descriptor: array of byte; # Legacy descriptor for the issuer's Styxintref adapter.
        Modref =>
            reference: ref Styxmodref->Cell; # Exact live reference to a publication on this pair.
        Mixed =>
            items: array of ref Field; # Ordered Data and Shared fields.
        Structure =>
            snapshot: ref Styxvalue->Value; # FVMG with undefined placeholders at attached paths.
            attachments: array of ref Attachment; # Exact live targets, resolved at the receiver.
        }
    };

    Attachment: adt
    {
        keys: array of ref Tablekey; # Nonempty path selecting one undefined own slot.
        pick {
        Shared =>
            cell: ref Cell; # Registry lease retained independently of the graph.
        Modref =>
            reference: ref Styxmodref->Cell; # Exact typed live export.
        }
    };

    Field: adt
    {
        pick {
        Data =>
            val: ref Styxvalue->Value; # Independent copy.
        Shared =>
            cell: ref Cell; # Live named cell.
        }
    };

    DefaultRecords: con -1; # Use the port's default receive view.
    MixedRecords, RawRecords, ByteRecords: con iota; # Typed, complete-frame and body views.
    ByteData: con 12; # Opaque record tag.
    RecordVector: con 14; # Complete field records in wire order.
    RecordStructure: con 15; # Complete graph, paths and live references.
    RecordPath: con 16; # Typed selector without a lease token.
    RecordSequence: con 13; # Complete adjacent S-records in the body.
    RecordInt, RecordByte, RecordBig: con iota+18; # Canonical integer S-record tags.

    SRecord: adt
    {
        wire: array of byte; # Validated wire snapshot; use methods to inspect it.
        recordLength: int; # Counted L of CRC, tag and body.
        crc5: int; # Header CRC5.
        crc: big; # Unsigned record CRC.
        crcWidth: int; # Number of octets in CRC.
        tagId: big; # Unsigned direction-local tag ID.
        bodySize: int; # Number of body bytes.
        lease: ref Sys->FD; # Native pin shared by received views and their children.
        length: fn(record: self ref SRecord): int;
        at: fn(record: self ref SRecord, index: int): int;
        bytes: fn(record: self ref SRecord): array of byte;
        typeName: fn(record: self ref SRecord): string;
        data: fn(record: self ref SRecord): ref SRecordData;
        nested: fn(record: self ref SRecord): list of ref SRecord;
    };

    SRecordData: adt
    {
        body: array of byte; # Byte body snapshot used when sending.
        origin: ref SRecord; # Optional framing metadata for received data.
        length: fn(data: self ref SRecordData): int;
        at: fn(data: self ref SRecordData, index: int): int;
        bytes: fn(data: self ref SRecordData): array of byte;
        typeName: fn(data: self ref SRecordData): string;
        nested: fn(data: self ref SRecordData): list of ref SRecord;
    };

    RecordMessage: adt
    {
        pick {
        Framed =>
            record: ref SRecord; # Pass the complete verified frame through.
        Bytes =>
            data: ref SRecordData; # Add one record envelope for opaque bytes.
        Typed =>
            message: ref Message; # Graph, vector or structured value.
        Byteval =>
            value: byte; # Unsigned eight-bit value.
        Intval =>
            value: int; # Exact signed 32-bit value.
        Bigval =>
            value: big; # Exact signed 64-bit value.
        Realval =>
            value: real; # IEEE binary64 value.
        Textval =>
            value: string; # Native Limbo string.
        Boolval =>
            value: int; # Logical zero or one.
        Nullval or Undefinedval =>
            reserved: int; # Zero, carries no payload.
        Reference =>
            target: ref Table; # Live slot; module-level typeof reports its effective type.
        }
    };

    RecordPort: adt
    {
        fd: ref Sys->FD; # Owned channel enrollment.
        mode: int; # Local default for recv.
        token: string; # Private channel capability in lowercase hex. Empty for named ports.

        # EN: Send one typed value, prepared body or complete checked frame.
        # RU: Отправить типизированное значение, подготовленное тело или полный проверенный кадр.
        send: fn(port: self ref RecordPort, message: ref RecordMessage, mode: int);

        # EN: Wait for a frame and select its typed, complete or body view. The hosted
        # compiler fills DefaultRecords when mode is omitted.
        # RU: Дождаться кадра и выбрать значение, полный кадр или его тело. При
        # вызове без mode компилятор подставляет DefaultRecords.
        recv: fn(port: self ref RecordPort, mode: int): ref RecordMessage;

        close: fn(port: self ref RecordPort);
    };

    # EN: Open an absolute path, create a private FIFO with an empty target, or
    # join one by token. Named capacity is 0..Maxslots. Private zero grows on
    # demand. Join uses the existing capacity. Mode applies to this fid only.
    # RU: Открыть абсолютный путь, создать частный FIFO при пустом target или
    # присоединиться по жетону. Для имени ёмкость 0..Maxslots, у частной очереди
    # ноль допускает рост. При входе ёмкость общая. Режим действует для этого fid.
    openrecord: fn(target: string, slots, mode: int): ref RecordPort;

    # EN: Copy standalone opaque bytes or inspect one exact complete S-record.
    # RU: Скопировать самостоятельные байты или проверить одну полную S-запись.
    recorddata: fn(bytes: array of byte): ref SRecordData;
    srecord: fn(wire: array of byte): ref SRecord;

    Tablekey: adt
    {
        kind: int; # Internal numeric, string or legacy selector tag.
        name: string; # Counted string key when applicable.
        index: big; # Numeric key when applicable.
    };

    Projectedslot: adt
    {
        node: ref Styxvalue->Node; # Exact containing graph node, nil for a root reference.
        key: ref Tablekey; # Own slot of that node, nil at the root.
        attachment: ref Attachment; # Borrowed source capability.
    };

    Projection: adt
    {
        snapshot: ref Styxvalue->Value; # Copied data as a complete portable value.
        graph: ref Styxvalue->DataGraph; # Parsed container identities for attached slots.
        slots: array of Projectedslot; # Exact own slots, independent of paths used to reach them.
        local: int; # A locally created graph can be edited and published as copied data.
        closed: int; # Set by close on any member of this family.
    };

    Table: adt
    {
        cell: ref Cell; # Independent lease shared by this family of views.
        keys: array of ref Tablekey; # Immutable route from the sampled root.
        projection: ref Projection; # Optional structured message and lifetime flag.

        # EN: Extend by a counted string key.
        # RU: Добавить строковый ключ.
        selectname: fn(table: self ref Table, name: string): ref Table;

        # EN: Extend by a nonnegative numeric key.
        # RU: Добавить неотрицательный числовой ключ.
        selectindex: fn(table: self ref Table, index: int): ref Table;

        # EN: Extend by a UInt32 graph key supplied as big.
        # RU: Добавить ключ UInt32 графа, переданный как big.
        selectbig: fn(table: self ref Table, index: big): ref Table;

        # EN: Acquire an independent Cell for the exact selected path.
        # RU: Получить независимую Cell для выбранного пути с типами ключей.
        capture: fn(table: self ref Table): ref Cell;

        # EN: Read the selected value or graph as owned data.
        # RU: Прочитать выбранное значение или граф во владение.
        val: fn(table: self ref Table): ref Styxvalue->Value;

        # EN: Write one boxed value with a revision check.
        # RU: Записать упакованное значение с проверкой ревизии.
        putval: fn(table: self ref Table, val: ref Styxvalue->Value);

        # EN: Protect the selected existing own key in a local hybrid Table.
        # RU: Защитить выбранный существующий собственный ключ локального Table.
        lock: fn(table: self ref Table);

        # EN: Protect all own slots and the shape of the selected local hybrid Table.
        # RU: Защитить собственные слоты и форму выбранного локального Table.
        seal: fn(table: self ref Table);

        # EN: Delete the selected own key. Return zero for absent or protected keys.
        # RU: Удалить выбранный собственный ключ. Для отсутствующего или защищённого вернуть ноль.
        delete: fn(table: self ref Table): int;

        # EN: Read an exact Int32.
        # RU: Прочитать точный Int32.
        asint: fn(table: self ref Table): int;

        # EN: Read a signed big without binary64 precision loss.
        # RU: Прочитать знаковый big без потери точности binary64.
        asbig: fn(table: self ref Table): big;

        # EN: Read one binary64 Number.
        # RU: Прочитать одно число binary64.
        asreal: fn(table: self ref Table): real;

        # EN: Read one UTF-8 string.
        # RU: Прочитать строку UTF-8.
        asstring: fn(table: self ref Table): string;

        # EN: Write an Int32 and return it.
        # RU: Записать Int32 и вернуть его.
        putint: fn(table: self ref Table, val: int): int;

        # EN: Write a signed big and return it.
        # RU: Записать знаковый big и вернуть его.
        putbig: fn(table: self ref Table, val: big): big;

        # EN: Write a binary64 Number and return it.
        # RU: Записать binary64 и вернуть его.
        putreal: fn(table: self ref Table, val: real): real;

        # EN: Write a counted UTF-8 string and return it.
        # RU: Записать строку UTF-8 с длиной и вернуть её.
        putstring: fn(table: self ref Table, val: string): string;

        # EN: Store a same-cell link or an independent snapshot.
        # RU: Сохранить ссылку внутри ячейки или независимый снимок.
        puttable: fn(table: self ref Table, source_table: ref Table): ref Table;

        # EN: Retire the lease shared by this family of views.
        # RU: Закрыть общую аренду этой группы представлений.
        close: fn(table: self ref Table);
    };

    Cell: adt
    {
        fd: ref Sys->FD; # Owned lease preserving the cell independently of the channel.
        frame: array of byte; # Private descriptor copy for forwarding.

        # EN: Read the current tagged value frame.
        # RU: Прочитать текущий кадр значения с тегом.
        get: fn(cell: self ref Cell): array of byte;

        # EN: Replace the value with a complete tagged frame.
        # RU: Заменить значение полным кадром с тегом.
        set: fn(cell: self ref Cell, val: array of byte);

        # EN: Get the current revision and complete value in one server operation.
        # RU: Получить текущую ревизию и полное значение одной командой сервера.
        sample: fn(cell: self ref Cell): (array of byte, array of byte);

        # EN: Replace value only at revision. Return one for applied, zero for conflict.
        # RU: Заменить значение только при revision. Единица при записи, ноль при конфликте.
        commit: fn(cell: self ref Cell, revision, val: array of byte): int;

        # EN: Offer one detached FVMG value at revision. Return zero on conflict or unavailable creator.
        # RU: Предложить отделённое FVMG для revision. При конфликте или уходе создателя вернуть ноль.
        offer: fn(cell: self ref Cell, revision: array of byte, val: ref Styxvalue->Value): int;

        # EN: Consume the creator's current offer. Return (nil, nil) for an empty queue.
        # RU: Принять текущее предложение через fid создателя. При пустой очереди вернуть (nil, nil).
        recvoffer: fn(cell: self ref Cell): (array of byte, ref Styxvalue->Value);

        # EN: Read and decode the shared value or an authored snapshot as detached data.
        # RU: Прочитать общее значение или классовый снимок как отсоединённые данные.
        getval: fn(cell: self ref Cell): ref Styxvalue->Value;

        # EN: Encode and atomically replace the cell value.
        # RU: Закодировать и атомарно заменить значение ячейки.
        setval: fn(cell: self ref Cell, val: ref Styxvalue->Value);

        # EN: Open an independent lease for keys relative to this cell.
        # RU: Открыть отдельную аренду ключей относительно этой ячейки.
        at: fn(cell: self ref Cell, keys: array of string): ref Cell;

        # EN: Open an indexed view which survives closure of this lease.
        # RU: Открыть индексируемое представление, переживающее закрытие этой аренды.
        view: fn(cell: self ref Cell): ref Table;

        # EN: Copy the descriptor for sending this same cell again.
        # RU: Скопировать дескриптор для повторной передачи той же ячейки.
        payload: fn(cell: self ref Cell): array of byte;

        # EN: Release this lease while other leases remain valid.
        # RU: Освободить эту аренду, сохраняя действительность остальных.
        close: fn(cell: self ref Cell);
    };

    # EN: Create an independent editable hybrid Table without opening a named lease.
    # RU: Создать собственный редактируемый гибридный Table без именованной аренды.
    newtable: fn(): ref Table;

    # EN: Report the selected Table value's type or its live export's declared type.
    # RU: Вернуть тип выбранного значения Table либо объявленный тип живого экспорта.
    typeof: fn(table: ref Table): string;

    # EN: Expose a structured message as a Table with typed live leaves.
    # RU: Представить структурированное сообщение как Table с живыми скалярами.
    project: fn(message: ref Message): ref Table;

    # EN: Pack as a complete frame or as a body with framing metadata. Default is RawRecords.
    # RU: Упаковать полный кадр или тело с метаданными. По умолчанию RawRecords.
    pack: fn(message: ref RecordMessage, mode: int): ref RecordMessage;

    # EN: Decode a prepared frame or body, keeping live references through the projection.
    # RU: Распаковать кадр или тело, сохраняя живые ссылки в выбранном представлении.
    unpack: fn(message: ref RecordMessage): ref RecordMessage;

    # EN: Operations of chan of array of byte, emitted by the hosted compiler.
    # RU: Операции chan of array of byte, которые подставляет хостовый компилятор.
    send: fn(channel: chan of array of byte, message: ref RecordMessage, mode: int);
    recv: fn(channel: chan of array of byte, mode: int): ref RecordMessage;

    # EN: Discard an unread carrier ticket if the application removes its bytes.
    # RU: Сбросить непрочитанный жетон, если приложение удаляет его байты.
    dropcarrier: fn(frame: array of byte);


    # EN: Attach a frame received from a channel before its next operation.
    # RU: Принять полученный кадр ссылки до следующей операции на канале.
    adopt: fn(frame: array of byte): ref Cell;

    # EN: Create one shared value cell. The returned Cell is its first lease.
    # RU: Создать общую ячейку значения. Возвращаемый Cell — её первая аренда.
    share: fn(val: array of byte): ref Cell;

    # EN: Create a shared cell from a typed value and return its first lease.
    # RU: Создать общую ячейку из типизированного значения и вернуть первую аренду.
    shareval: fn(val: ref Styxvalue->Value): ref Cell;

    # EN: Create a graph cell from a complete authored frame or null. Retain the creator lease to approve new frames.
    # RU: Создать ячейку из полного классового кадра или null. Удерживать аренду создателя для допуска новых кадров.
    sharegraph: fn(frame: array of byte): ref Cell;

    # EN: Load Sys and initialize the typed codec if available.
    # RU: Загрузить Sys и инициализировать типизированный кодек, если он доступен.
    init: fn();

    # EN: Read the live opted-in registry as one UTF-8 diagnostic line.
    # RU: Прочитать включённую статистику работающего реестра одной строкой UTF-8.
    stats: fn(): string;

    # EN: Open target in mixed mode with default capacity. See openrecord.
    # RU: Открыть target в смешанном режиме с ёмкостью по умолчанию. См. openrecord.
    open: fn(target: string): ref RecordPort;

};
