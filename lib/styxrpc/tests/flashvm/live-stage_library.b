# Copyright (c) 2026 bhgv
# EN: Compiled exports for typed lists, explicit sparse arrays and copy-back with live channels.
# RU: Скомпилированные экспорты списков, явной разреженности и обратной записи с каналами.
implement Library;
include "bigtable.m";

Library: module {
    Box: adt {
        value: big; # Changed in the same call that issues a channel.
    };
    words: fn(items: list of (string, big)): list of (string, big);
    sparse: fn(values: (int, array of (int, string))): (int, array of (int, string));
    combine: fn(box: ref Box, input: chan of int): (ref Box, chan of big);
    newtable: fn(): ref Bigtable->Handle;
    update: fn(table: ref Bigtable->Handle): chan of big;
    Width: adt {
        width: big; # Same field type as Box, with a different name.
    };
    Bundle: adt {
        item: ref Box;           # Updated in place.
        bounds: ref Width;       # Replaced by a fresh reference.
        note: (int, ref Width);  # Scalar and ref changes inside one tuple.
    };
    touch: fn(left: ref Box, right: ref Width): int;
    Fieldbox: adt {
        number: int;
        text: string;
        child: ref Width;
        values: array of int;
    };
    fields: fn(): (chan of ref Fieldbox, chan of int);
    owned: fn(): (chan of ref Fieldbox, chan of int);
    churn: fn(total: int): (chan of ref Fieldbox, chan of int);
    Rows: adt { items: array of (int, int); };
    rows: fn(): (chan of ref Rows, chan of int);
    revise: fn(entry: ref Bundle): (ref Bundle, ref Width);
    WideMin: con big "-9223372036854775808"; # Reflect the exact value in C, Limbo and AS2.
    Sun: con "☀"; # Keep compiler metadata and the exported ABI independent.
    Packet: adt {
        sequence: int;
        text: string;
        missing: string;
    };
    carry: fn(input: chan of Packet): Packet;
    octets: fn(data: array of byte): array of byte;
};


# EN: Confirm writes at the original object and require its identity on echo.
# RU: Подтвердить запись у оригинала и потребовать его идентичность при возврате.
observe_fields(box: ref Fieldbox, data: chan of ref Fieldbox, report: chan of int)
{
    ready := <-report;
    again := <-data;
    valid := ready == 1 && again == box && box.number == 29 && box.text == "confirmed" && box.values[1] == 59;
    report <-= valid;
}


# EN: Issue a compound object and a separate confirmation port.
# RU: Выдать составной объект и отдельный канал подтверждения.
fields(): (chan of ref Fieldbox, chan of int)
{
    box := ref Fieldbox(7, "initial", ref Width(big 19), array[] of {3, 5});
    data := chan[1] of ref Fieldbox;
    report := chan of int;
    data <-= box;
    spawn observe_fields(box, data, report);
    return (data, report);
}


# EN: Mutate a foreign original and return the exact reference under the same channel.
# RU: Изменить чужой оригинал и вернуть точную ссылку тем же каналом.
mutate_owned(data: chan of ref Fieldbox, report: chan of int)
{
    item := <-data;
    if (item == nil || item.number != 15 || item.text != "native" || len item.values != 2) {
        raise "foreign object did not expose its declared fields";
    }
    item.number += 8;
    item.text = "changed";
    values := item.values;
    values[0] += 10;
    child := item.child;
    if (child != nil) {
        child.width += big 3;
    }
    data <-= item;
    report <-= 1;
}


# EN: Return synchronous data and confirmation channels for a foreign object.
# RU: Выдать синхронные каналы данных и подтверждения для чужого объекта.
owned(): (chan of ref Fieldbox, chan of int)
{
    data := chan of ref Fieldbox;
    signal := chan of int;
    spawn mutate_owned(data, signal);
    return (data, signal);
}

# EN: Touch and drop each distinct Flash original before acknowledging it.
# RU: Обратиться к каждому оригиналу Flash и отпустить его до подтверждения.
drop_owned(data: chan of ref Fieldbox, report: chan of int, total: int)
{
    for (i := 0; i < total; ++i) {
        item := <-data;
        value := item.number;
        item = nil;
        report <-= value;
    }
}

churn(total: int): (chan of ref Fieldbox, chan of int)
{
    data := chan of ref Fieldbox;
    report := chan of int;
    spawn drop_owned(data, report, total);
    return (data, report);
}

# EN: The received tuple replacement must reach the original native array.
# RU: Замена принятого кортежа должна дойти до исходного нативного массива.
observe_rows(box: ref Rows, report: chan of int)
{
    ready := <-report;
    (first, second) := box.items[1];
    report <-= ready && first == 21 && second == 34;
}

rows(): (chan of ref Rows, chan of int)
{
    box := ref Rows(array[] of {(1, 2), (3, 5)});
    data := chan[1] of ref Rows;
    report := chan of int;
    data <-= box;
    spawn observe_rows(box, report);
    return (data, report);
}

# EN: Receive two native ADTs by value and return one with a changed field.
# RU: Принять два нативных ADT по значению и вернуть один с изменённым полем.
carry(input: chan of Packet): Packet
{
    first := <-input;
    second := <-input;
    if (first.sequence != 8 || first.text != "other word" || first.missing != nil ||
        second.sequence != 17 || second.text != "native" || second.missing != nil) {
        raise "incorrect typed ADT input";
    }
    return Packet(first.sequence + 1, first.text, nil);
}


# EN: Verify list order and native tuple heads, preserving the empty/nil list.
# RU: Сверить порядок списка и нативные кортежи, сохраняя пустой список nil.
words(items: list of (string, big)): list of (string, big)
{
    if (items == nil) {
        return nil;
    }
    if (len items != 2) {
        raise "wrong list length";
    }
    (first, minimum) := hd items;
    (second, maximum) := hd tl items;
    if (first != "☀" || second != "end" ||
        minimum != big "-9223372036854775808" || maximum != big "9223372036854775807") {
        raise "wrong typed list values";
    }
    return (second, maximum - big 1) :: (first, minimum + big 1) :: nil;
}


# EN: Keep the logical length and move one explicitly present slot.
# RU: Сохранить логическую длину и перенести один явно присутствующий слот.
sparse(values: (int, array of (int, string))): (int, array of (int, string))
{
    (length, slots) := values;
    if (length != 12 || len slots != 2) {
        raise "wrong sparse extent";
    }
    (first, left) := slots[0];
    (second, right) := slots[1];
    if (first != 2 || left != "☀" || second != 5 || right != "end") {
        raise "wrong sparse tuple";
    }
    slots[1] = (9, "moved");
    return (length, slots);
}


# EN: Mutate the copied ref, return its identity, and issue an independently leased queue.
# RU: Изменить копию ref, вернуть её идентичность и выдать отдельную аренду очереди.
combine(box: ref Box, input: chan of int): (ref Box, chan of big)
{
    step := <-input;
    if (step != 7 || box == nil || box.value != big "-9223372036854775808") {
        raise "wrong mixed call";
    }
    box.value += big step;
    output := chan[1] of big;
    output <-= box.value;
    return (box, output);
}


# EN: Return a local hybrid table snapshot to be passed alongside a later channel result.
# RU: Вернуть снимок гибридной таблицы для вызова с каналом результата.
newtable(): ref Bigtable->Handle
{
    tables := load Bigtable Bigtable->PATH;
    return tables->create();
}


# EN: Stage a table key patch and a leased channel from the same call.
# RU: Подготовить патч ключа таблицы и аренду канала в одном вызове.
update(table: ref Bigtable->Handle): chan of big
{
    tables := load Bigtable Bigtable->PATH;
    if (tables->settext(table, "wide", big "9223372036854775807") != tables->Ok) {
        raise "cannot update table";
    }
    output := chan[1] of big;
    output <-= big "-9223372036854775808";
    return output;
}



# EN: Change two equally shaped but differently named flat refs in the same call.
# RU: Изменить две одинаковые по схеме плоские ссылки с разными именами за вызов.
touch(left: ref Box, right: ref Width): int
{
    left.value += big 12;
    right.width += big 3;
    return 1;
}


# EN: Update a retained child and replace two slots with a new shared ref.
# RU: Изменить удержанное поле и заполнить два слота общей новой ссылкой.
revise(entry: ref Bundle): (ref Bundle, ref Width)
{
    entry.item.value += big 1;
    entry.bounds = ref Width(big 77);
    (number, nil) := entry.note;
    entry.note = (number + 1, entry.bounds);
    return (entry, entry.bounds);
}


# EN: Change the first copied byte and return the same native array shape.
# RU: Изменить первый байт копии и вернуть массив того же нативного типа.
octets(data: array of byte): array of byte
{
    if (len data) {
        data[0] ^= byte 255;
    }
    return data;
}
