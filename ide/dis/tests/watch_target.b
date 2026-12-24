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
    sentinel := big 9007199254740993;
    for (;;) {
        hold(sys, sentinel);
    }
}


# EN: Keep the worker's caller frame present at every pause once this callee starts.
# RU: После входа сюда сохранять кадр вызывающей функции при каждой остановке.
hold(sys: Sys, interval: big)
{
    delay := int (interval % big 150) + 150;
    for (;;) {
        sys->sleep(delay);
    }
}
