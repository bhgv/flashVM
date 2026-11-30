# Copyright (c) 2026 bhgv
# EN: Check live inline array slots and nested fields from the same retained buffer.
# RU: Проверить живые встроенные элементы и вложенные поля исходного буфера.
implement Test;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";

Test: module { init: fn(); };
Metric: adt { amount: big; };
Row: adt
{
    label: string;
    metrics: array of Metric; # A second by-value array in the first record.
};

Board: adt
{
    rows: array of Row;
    empty: array of Row; # Nil array publishes an empty Array.
};

sys: Sys; # Runtime paths and SWF upload.
fields: Styxfield; # Owner of the published groups.
named: Styxnamed; # Exchange and local projections.
Group, Field: import fields;
RecordPort, Table, RecordMessage, Message: import named;

include "named_record_checks.b";
Base: con "/mounted/inline-record.dis/.var/"; # Prepared by the pair runner.
samples: int; # Number of calls to the source expression.
indices: int; # Number of evaluations of the index in a direct field capture.

include "named_movie_upload.b";


# EN: Return one borrowed array handle, counting evaluation of the publication argument.
# RU: Вернуть дескриптор массива, подсчитав вычисления аргумента публикации.
sample(items: array of Row): array of Row
{
    ++samples;
    return items;
}

# EN: Count evaluation of an index before its native field is published.
# RU: Подсчитать вычисления индекса до публикации нативного поля.
index(): int
{
    ++indices;
    return 1;
}

# EN: Verify direct ref capture and write back through a local view of its lease.
# RU: Проверить прямой захват ref и запись через локальное представление ссылки.
verifyref(entries: array of Row)
{
    field := fields->publishstringref(Base+"direct", 1, ref sample(entries)[index()].label);
    view := named->project(ref Message.Modref(field.reference));
    view.putstring("direct");
    if (entries[1].label != "direct" || indices != 1 || samples != 2) {
        raise "direct capture did not keep the exact evaluated slot";
    }
    view.close();
    field.close();
}

# EN: Fail on a nested inline reservation and withdraw an earlier independently written slot.
# RU: Получить отказ на вложенном слоте и снять ранее опубликованное поле.
rollback(board: ref Board, metrics: array of Metric)
{
    busy := fields->publishbigref(Base+"busy-rows.0-metrics.0-amount", 1, ref metrics[0].amount);
    refused := 0;
    {
        group := fields->publishrecord(Base+"busy", 1, board);
        group.close();
    } exception {
    "*" =>
        refused = 1;
    }
    busy.close();
    (status, nil) := sys->stat(Base+"busy-rows.0-label");
    if (!refused || status == 0) {
        raise "inline row left a partial publication after a collision";
    }
}


# EN: Publish via both ordinary entry points and verify the original array, not a copy.
# RU: Опубликовать через обе обычные точки входа и проверить исходный массив.
init()
{
    sys = load Sys Sys->PATH;
    fields = load Styxfield Styxfield->PATH;
    named = load Styxnamed Styxnamed->PATH;
    fields->init();
    named->init();
    metrics := array[] of {Metric(big 9007199254740992)};
    entries := array[] of {Row("old", metrics), Row("old", nil)};
    board := ref Board(entries, nil);
    enclosed := fields->publishrecord(Base+"board", 1, board);
    readable := fields->publishrecords(Base+"readable", 0, sample(entries));
    replacement := array[] of {Metric(big 44)};
    entries[0] = Row("current", replacement); # Scalar points to slot 0, child array stays anchored.
    board.rows = nil; # Does not redirect the published receiver.

    local := named->project(enclosed.message);
    local.rows[1].label = "second";
    if (entries[1].label != "second" || string local.rows[0].label != "current") {
        raise "inline slots were copied instead of holding the original buffer";
    }
    local.close();
    port := named->open("/inline-record-rpc");
    start("inline-record.swf");
    port.send(ref RecordMessage.Typed(enclosed.message));
    port.send(ref RecordMessage.Typed(readable.message));
    proof := wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || proof[0] != byte Styxnamed->Text ||
        string proof[1:] != "2,0,current,first,second,9007199254740993" || samples != 1 ||
        entries[0].label != "first" || entries[1].label != "second" ||
        metrics[0].amount != big 9007199254740993 || replacement[0].amount != big 44) {
        raise sys->sprint("inline record proof: %s", string proof[1:]);
    }
    readable.close();
    enclosed.close();
    (status, nil) := sys->stat(Base+"board-rows.0-metrics.0-amount");
    if (status == 0) {
        raise "closing inline records left a nested export";
    }
    board.rows = entries;
    rollback(board, replacement);
    verifyref(entries);
    port.close();
    sys->print("PASS native inline-record RPC paired VMs\n");
}
