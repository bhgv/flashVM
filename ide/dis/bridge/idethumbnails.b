implement Idethumbnails;
include "idethumbnails.m";


# Keep readable portrait cards; overflowing owners are reached by shelf scrolling.
# count is the number of live owners, including minimized ones. No mutable state.
step(count, height: int): int
{
    return 136;
}


# Return the backing array ordinal for a live visible card. present is indexed by
# document identity-1; every array belongs to the caller. Invalid proposals return-1.
slot(order, present: array of int, rank: int): int
{
    if (rank < 0) {
        return -1;
    }
    for (index := 0; index < len order; index++) {
        identity := order[index];
        if (identity < 0 || identity >= len present || !present[identity]) {
            continue;
        }
        if (rank == 0) {
            return index;
        }
        rank--;
    }
    return -1;
}


# EN: Fit the pane's aspect ratio into the fixed-width card and caption.
# RU: Вписать пропорции окна в карточку постоянной ширины со строкой заголовка.
height(wide, high: int): int
{
    if (wide < 1) {
        wide = 1;
    }
    preview := (62 * high + wide / 2) / wide;
    if (preview < 12) {
        preview = 12;
    }
    return preview + 23;
}


# EN: Sum card heights and the inter-card spacing for shelf scroll bounds.
# RU: Сложить высоты карточек и интервалы для границ прокрутки полки.
extent(sizes: array of int): int
{
    total := 0;
    for (index := 0; index < len sizes; index++) {
        if (sizes[index] > 0) {
            total += sizes[index] + 8;
        }
    }
    return total;
}


# EN: Resolve a pixel offset to an index in the borrowed order. A reorder
# includes gaps and clamps to the first or last live card.
# RU: Найти индекс в порядке по смещению. Перестановка включает интервалы
# и ограничивается первой и последней карточкой.
at(order, sizes: array of int, offset, reorder: int): int
{
    if (offset < 0 && !reorder) {
        return -1;
    }
    last := -1;
    for (rank := 0; rank < len order; rank++) {
        index := order[rank];
        if (index < 0 || index >= len sizes || sizes[index] <= 0) {
            continue;
        }
        size := sizes[index];
        if (offset < size || (reorder && offset < size + 8)) {
            return rank;
        }
        if (offset < size + 8) {
            return -1;
        }
        offset -= size + 8;
        last = rank;
    }
    if (reorder) {
        return last;
    }
    return -1;
}
