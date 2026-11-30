# Copyright (c) 2026 bhgv
# EN: Project native variants into the same managed Table protocol as ordinary record rows.
# RU: Передать варианты через тот же протокол Table, что и обычные записи.
implement Test;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";

Test: module { init: fn(); };

Choice: adt
{
    id: int; # Common field included regardless of the active case.
    pick {
    Title or Caption =>
        text: string; # Distinct tags share one native layout.
        marks: array of int; # A live array available only in these cases.
    Count =>
        amount: big; # Read and write values outside the exact Number range.
    Empty =>
    }
};

sys: Sys; # Native filesystem and peer upload.
named: Styxnamed; # Named port and local Table materialization.
fields: Styxfield; # Original owners of the live publications.
RecordPort, Table, RecordMessage, Message: import named;

include "named_record_checks.b";
Group: import fields;
Base: con "/mounted/pick-record.dis/.var/"; # Parent created by the pair runner.

include "named_movie_upload.b";


# EN: Verify the original variant rather than a returned transport copy.
# RU: Проверить исходный вариант у владельца.
verifywrite(title, count: ref Choice)
{
    pick selected := title {
    Caption =>
        if (selected.id != 19 || selected.text != "flash" || selected.marks[0] != 27) {
            raise "Caption write did not reach its native owner";
        }
    * =>
        raise "Caption identity changed";
    }
    pick selected := count {
    Count =>
        if (selected.amount != big 9007199254740993) {
            raise "Count write lost native big precision";
        }
    * =>
        raise "Count identity changed";
    }
}


# EN: Publish one tagged value and an array containing shared, distinct and nil rows.
# RU: Опубликовать вариант и массив с общими, отдельными и пустыми ссылками.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    fields = load Styxfield Styxfield->PATH;
    if (sys == nil || named == nil || fields == nil) {
        raise "missing native pick adapters";
    }
    named->init();
    fields->init();
    title := ref Choice.Caption(7, "native", array[] of {12});
    count: ref Choice = ref Choice.Count(8, big 9007199254740992);
    empty: ref Choice = ref Choice.Empty(9);
    single := fields->publishrecord(Base+"single", 1, title);
    start("pick-record.swf");
    port := named->open("/pick-record-rpc");
    port.send(ref RecordMessage.Typed(single.message));
    proof := wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || proof[0] != byte Styxnamed->Text ||
        string proof[1:] != "false,Caption,7,native,12,undefined,Title,41,local,3,undefined") {
        raise sys->sprint("single pick proof: %s", string proof[1:]);
    }
    single.close();
    rows := array[5] of ref Choice;
    rows[0] = title;
    rows[1] = count;
    rows[2] = title;
    rows[4] = empty;
    grid := fields->publishrecords(Base+"grid", 1, rows);
    (inactive, nil) := sys->stat(Base+"grid-0-amount");
    if (inactive == 0) {
        raise "inactive pick case created a live export";
    }
    view := named->project(grid.message);
    view[2].id = 11;
    tag := string view[0].tag;
    identity := int view[0].id;
    emptyid := int view[4].id;
    if (tag != "Caption" || identity != 11 || emptyid != 9) {
        raise sys->sprint("native projection lost the case or row identity: %s, %d, %d", tag, identity, emptyid);
    }
    view.close();
    port.send(ref RecordMessage.Typed(grid.message));
    proof = wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || proof[0] != byte Styxnamed->Text ||
        string proof[1:] != "5,Caption,19,flash,27,Count,2,9007199254740993,undefined,null,Empty,1,9") {
        raise sys->sprint("pick row proof: %s", string proof[1:]);
    }
    verifywrite(title, count);
    grid.close();
    (remaining, nil) := sys->stat(Base+"grid-0-marks.0");
    if (remaining == 0) {
        raise "closing the group left an active case field";
    }
    port.close();
    sys->print("PASS native pick-record RPC paired VMs\n");
}
