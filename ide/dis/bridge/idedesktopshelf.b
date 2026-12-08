# Copyright (c) 2026 bhgv
# EN: Read proportional card geometry from the live layout model.
# RU: Вычислять пропорции эскизов по текущей компоновке окон.


# EN: Return one card height per document slot. Hidden and inactive MDI panes
# retain their card and use the same source bounds as a visible document.
# RU: Вернуть высоту эскиза для каждой ячейки. Скрытые документы и неактивные
# вкладки сохраняют карточку с размерами соответствующей панели.
thumbsizes(windows: array of ref Window, width, height: int): array of int
{
    sizes := array[len windows] of { * => 0 };
    for (index := 0; index < len windows; index++) {
        if (windows[index] != nil && windows[index].hidden != Parked) {
            (unusedx, unusedy, wide, high) := position(index, width, height, windows[index]);
            sizes[index] = thumbview->height(wide, high);
        }
    }
    return sizes;
}
