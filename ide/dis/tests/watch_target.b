# Copyright (c) 2026 bhgv
# EN: Keep an observable Limbo reference cycle rooted in a live frame.
# RU: Удерживать наблюдаемый цикл ссылок в живом кадре Limbo.
implement WatchTarget;
include "sys.m";

WatchTarget: module { init: fn(); };
Node: adt
{
    child: ref Node; # The fixture's back edge.
    count: int; # A live scalar kept beside the reference.
};


# EN: Notify the test once the exact roots are available, then keep executing.
# RU: Уведомить проверку о создании корней и продолжать выполнение.
init()
{
    sys := load Sys Sys->PATH;
    root := ref Node(nil, 7);
    root.child = root;
    spawn worker(sys);
    sys->print("watch ready\n");
    for (count := 0;; ++count) {
        root.count = count;
        if ((count & 1023) == 0) {
            sys->sleep(1);
        }
    }
}


# EN: Keep a distinct caller local alive while the child frame waits.
# RU: Удерживать отдельную локальную переменную вызывающего кадра во время ожидания.
worker(sys: Sys)
{
    sentinel := 9731;
    for (;;) {
        hold(sys, sentinel);
        ++sentinel;
    }
}


# EN: Hold a nested Dis frame long enough for a cooperative debugger pause.
# RU: Удерживать вложенный кадр Dis до кооперативной остановки отладчиком.
hold(sys: Sys, interval: int)
{
    sys->sleep(interval % 150 + 150);
}
