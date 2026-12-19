# Copyright (c) 2026 bhgv
# EN: Arm a separate FlashVM fixture before starting the paired AS3 desktop.
# RU: Подготовить отдельную цель FlashVM перед запуском парного рабочего стола AS3.

implement AttachedDesktop;
include "sys.m";

AttachedDesktop: module { init: fn(); };
PairedDesktop: module { init: fn(); };


# EN: Upload the fixture and retain a source breakpoint. The AS3 desktop owns the subsequent commands.
# RU: Загрузить ролик и установить точку исходника. Дальнейшие команды идут из AS3.
init()
{
    sys := load Sys Sys->PATH;
    file := sys->open("/debug.swf", Sys->OREAD);
    target := sys->open("/debug-target/.upload", Sys->OWRITE);
    data := array[4096] of byte;
    if (file == nil || target == nil || (size := sys->readn(file, data[4:], len data-4)) <= 0 ||
        size >= len data-4) {
        raise sys->sprint("fail: attached debugger fixture: %r");
    }
    data[0] = byte (size >> 24);
    data[1] = byte (size >> 16);
    data[2] = byte (size >> 8);
    data[3] = byte size;
    if (sys->write(target, data, size+4) != size+4) {
        raise sys->sprint("fail: attached upload: %r");
    }
    file = nil;
    target = sys->open("/debug-target/.state", Sys->OWRITE);
    arm := array of byte "debug\n";
    if (target == nil || sys->write(target, arm, len arm) != len arm) {
        raise sys->sprint("fail: arm attached debugger: %r");
    }
    tasks := sys->open("/check-tasks", Sys->OREAD) != nil;
    if (!tasks) {
        target = sys->open("/debug-target/.state", Sys->OWRITE);
        point := array of byte "break-line 3 d0a1d186d0b5d0bdd0b02e617332\n";
        if (target == nil || sys->write(target, point, len point) != len point) {
            raise sys->sprint("fail: attached breakpoint: %r");
        }
    }
    target = nil;
    desktop := load PairedDesktop "desktop-paired.dis";
    if (desktop == nil) {
        raise sys->sprint("fail: paired desktop: %r");
    }
    closewatch := sys->open("/close-watch", Sys->OREAD) != nil;
    desktop->init();
    resumeowner(sys, tasks, closewatch);
}


# EN: Verify the retained stop and expected fixture breakpoints after each exit, then resume on a new fid.
# RU: Проверить удерживаемую остановку и ожидаемые точки сценария после выхода, затем продолжить через новый fid.
resumeowner(sys: Sys, tasks, closewatch: int)
{
    target := sys->open("/debug-target/.state", Sys->OREAD);
    bytes := array[4096] of byte;
    if (target == nil || (size := sys->read(target, bytes, len bytes)) <= 0) {
        raise sys->sprint("fail: state after detach: %r");
    }
    (nil, fields) := sys->tokenize(string bytes[:size], "\n");
    retained := 0;
    stop := "";
    selected := "";
    original := 0;
    replacement := 0;
    for (; fields != nil; fields = tl fields) {
        row := hd fields;
        if (row == "debug.state=stopped") {
            retained = 1;
        } else if (len row > 11 && row[:11] == "debug.stop=") {
            stop = row[11:];
        } else if (len row > 13 && row[:13] == "debug.target=") {
            selected = row[13:];
        } else if (len row > 14 && row[:14] == "debug.point=3 ") {
            original = 1;
        } else if (len row > 14 && row[:14] == "debug.point=9 ") {
            replacement = 1;
        }
    }
    if (!retained || stop == "" || (tasks && (selected == "" || selected == "0"))) {
        raise "fail: detached VM lost its stop";
    }
    expectedpoint := !closewatch;
    if (!tasks && (original || replacement != expectedpoint)) {
        raise "fail: attached source edits did not change the target breakpoints";
    }
    if (!tasks && replacement) {
        target = sys->open("/debug-target/.state", Sys->OWRITE);
        cleared := array of byte "clear-line 9 d0a1d186d0b5d0bdd0b02e617332\n";
        if (target == nil || sys->write(target, cleared, len cleared) != len cleared) {
            raise sys->sprint("fail: clear the final fixture breakpoint: %r");
        }
    }
    target = sys->open("/debug-target/.state", Sys->OWRITE);
    resumed := array of byte ("continue " + stop + "\n");
    if (target == nil || sys->write(target, resumed, len resumed) != len resumed) {
        raise sys->sprint("fail: independently resume detached VM: %r");
    }
}
