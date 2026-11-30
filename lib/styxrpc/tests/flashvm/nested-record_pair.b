# Copyright (c) 2026 bhgv
# EN: Publish nested native row arrays and retain their original typed owners.
# RU: Опубликовать вложенные массивы строк с удержанием исходных типизированных владельцев.
implement Test;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";

Test: module { init: fn(); };

Metric: adt
{
    value: big; # Exact signed native counter retained by the nested row.
};

Choice: adt
{
    id: int; # Shared by both variants.
    pick {
    Caption =>
        text: string;
    Count =>
        metrics: array of ref Metric; # Only present in this case.
    }
};

Layout: adt
{
    rows: array of ref Choice; # Published from an inline member.
    empty: array of ref Metric; # A nil array has empty Array shape.
};

Board: adt
{
    label: string;
    layout: Layout;
    footer: ref Layout; # Nil ancestry must fail without leaving a partial group.
    featured: ref Choice; # Tagged reference captured separately from the array.
    missing: ref Choice; # A nil tagged field has null shape.
};

sys: Sys; # Filesystem verification and SWF upload.
named: Styxnamed; # Paired port and local projection.
fields: Styxfield; # Owner of exact scalar exports.
Group, Field: import fields;
RecordPort, Table, RecordMessage, Message: import named;

include "named_record_checks.b";
Base: con "/mounted/nested-record.dis/.var/"; # Parent created by the pair runner.
include "named_movie_upload.b";


# EN: Exercise both rollback paths before sending anything to the peer.
# RU: Проверить оба пути отката до отправки данных участнику пары.
verifyrollback(board: ref Board, metric: ref Metric)
{
    refused := 0;
    saved := board.footer;
    board.footer = nil;
    {
        group := fields->publishrecord(Base+"missing", 1, board);
        group.close();
    } exception {
    "nil ancestor of a Styxfield record array" =>
        refused = 1;
    }
    board.footer = saved;
    (status, nil) := sys->stat(Base+"missing-label");
    if (!refused || status == 0) {
        raise "nil nested path left a partial projection";
    }

    busy := fields->publishbigref(Base+"conflict-layout.rows.2-metrics.0-value", 1, ref metric.value);
    refused = 0;
    {
        group := fields->publishrecord(Base+"conflict", 1, board);
        group.close();
    } exception {
    "*" =>
        refused = 1;
    }
    busy.close();
    (status, nil) = sys->stat(Base+"conflict-layout.rows.0-text");
    if (!refused || status == 0) {
        raise "nested reservation conflict left an earlier row active";
    }

    rows := board.layout.rows;
    board.layout.rows = array[64] of ref Choice;
    refused = 0;
    {
        group := fields->publishrecord(Base+"limit", 1, board);
        group.close();
    } exception {
    "too many Styxfield record rows" =>
        refused = 1;
    }
    board.layout.rows = rows;
    (status, nil) = sys->stat(Base+"limit-label");
    if (!refused || status == 0) {
        raise "record position budget did not roll back the group";
    }
}


# EN: Verify the native referents after the peer writes through two array levels.
# RU: Проверить нативные объекты после записи участника через два уровня массивов.
verifyvalues(board: ref Board, caption: ref Choice, metric: ref Metric)
{
    pick row := caption {
    Caption =>
        if (row.id != 71 || row.text != "edited" ||
            metric.value != big 9007199254740993 || board.label != "changed") {
            raise "nested writes lost the original referents";
        }
    * =>
        raise "native caption changed its tag";
    }
}


# EN: Capture one Board and an array of Boards using the same nested layout.
# RU: Захватить Board и массив Board через одну раскладку вложенных строк.
init()
{
    sys = load Sys Sys->PATH;
    fields = load Styxfield Styxfield->PATH;
    named = load Styxnamed Styxnamed->PATH;
    named->init();
    fields->init();
    caption: ref Choice = ref Choice.Caption(4, "source");
    metric := ref Metric(big 9007199254740992);
    count: ref Choice = ref Choice.Count(6, array[] of {metric, metric});
    saved := array[] of {caption, caption, count, nil};
    board := ref Board("board", Layout(saved, nil), ref Layout(nil, nil), caption, nil);
    verifyrollback(board, metric);
    group := fields->publishrecord(Base+"board", 1, board);
    board.layout.rows = array[0] of ref Choice;
    board.featured = count;
    saved[0] = count;
    local := named->project(group.message);
    local.layout.rows[1].id = 63;
    if (int local.layout.rows[0].id != 63) {
        raise "local projection lost the shared nested row";
    }
    local.close();
    port := named->open("/nested-record-rpc");
    start("nested-record.swf");
    port.send(ref RecordMessage.Typed(group.message));
    proof := wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || proof[0] != byte Styxnamed->Text ||
        string proof[1:] != "4,63,Caption,false,71,edited,9007199254740993,null,0,0,changed,Caption,edited,null") {
        raise sys->sprint("nested projection proof: %s", string proof[1:]);
    }
    verifyvalues(board, caption, metric);
    group.close();
    (status, nil) := sys->stat(Base+"board-layout.rows.2-metrics.0-value");
    if (status == 0) {
        raise "closing the outer group left a nested export";
    }
    board.layout.rows = array[] of {caption};
    board.featured = nil;
    all := fields->publishrecords(Base+"all", 1, array[] of {board, board});
    port.send(ref RecordMessage.Typed(all.message));
    proof = wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || proof[0] != byte Styxnamed->Text ||
        string proof[1:] != "changed,71,Caption") {
        raise sys->sprint("nested row in toplevel array: %s", string proof[1:]);
    }
    all.close();
    port.close();
    sys->print("PASS native nested-record RPC paired VMs\n");
}
