# Copyright (c) 2026 bhgv
# EN: Keep a typed list and large arrays of scalars and inline records at consecutive stops.
# RU: Удерживать типизированный список и большие массивы чисел и записей на соседних остановках.
implement Paged;
include "sys.m";
Paged: module {init: fn();};
Cell: adt { amount: int; shared: ref Shared; };
Shared: adt { tag: int; };


# EN: Advance exactly one visible field in each watched array after the retained line executes.
# RU: Менять ровно одно видимое поле каждого массива после выполнения строки остановки.
init()
{
    sys := load Sys Sys->PATH;
    identity := ref Shared(51);
    queue := identity :: identity :: nil;
    samples := array[45] of int;
    cells := array[41] of Cell;
    cells[32] = Cell(332, identity);
    cells[37] = Cell(337, identity);
    samples[36] = 1036;
    samples[44] = 1044;
    window := samples[4:45];
    for (;;) {
        sys->sleep(20); # page stop
        samples[36]++;
        cells[37].amount++;
        if ((hd queue).tag == 0 || window[32] == 0) {
            return;
        }
    }
}
