# Copyright (c) 2026 bhgv
# EN: Receive one released stroke as ordered, bounded pieces of copied data.
# RU: Принять завершённый штрих упорядоченными фрагментами скопированных данных.


# EN: Assembly lives only in the desktop's input turn, for one view ticket.
# RU: Буфер принадлежит текущему циклу ввода рабочего стола и одному билету.
PairedInk: adt
{
    slot: int; # Stable vector pane 1..8.
    revision: int; # Source revision from its vector declaration.
    x: int; # Window pixel of the initial press.
    y: int; # Window pixel of the initial press.
    width: int; # Bytes per sample. Zero carries one fitted outline.
    used: int; # Number of bytes already accepted.
    points: array of byte; # Immutable packed points when complete.
};


# EN: Append a fragment for the current ticket. Payload is eight hex digits
# each for pane, revision, sample offset and total. Optional 't' adds six
# elapsed-time digits to each five-digit point. Marker 'v' carries two packed
# endpoints and one fitted path. The current input turn owns the assembly.
# RU: Добавить фрагмент текущего билета. Панель, ревизия, смещение и число
# точек задаются по восемь шестнадцатеричных цифр. Маркер 't' добавляет шесть
# цифр времени к пяти цифрам каждой точки. Маркер 'v' передаёт две упакованные
# точки и готовый контур. Буфер принадлежит текущему циклу ввода.
appendink(codec: Uibridge, event: ref Uibridge->Message, ticket: int,
          stroke: ref PairedInk): ref PairedInk
{
    bytes := array of byte event.text;
    start := 32;
    width := 5;
    if (event.flags != ticket || len bytes <= start) {
        return nil;
    }
    (slotok, slot) := codec->parseword(bytes, 0);
    (revisionok, revision) := codec->parseword(bytes, 8);
    (offsetok, offset) := codec->parseword(bytes, 16);
    (countok, count) := codec->parseword(bytes, 24);
    if (!slotok || !revisionok || !offsetok || !countok || slot < 1 || slot > Idedesktop->MaxWindows ||
        revision < 0 || count < 2 || count > Idevector->MaxNodes || offset < 0 || offset > count) {
        return nil;
    }
    if (int bytes[start] == 'v') {
        # A detached FlashVM worker can send a complete straight-stroke contour.
        # Its two packed endpoints preserve the fallback through Boolean painting.
        outline := bytes[start+1:];
        if (offset != 0 || count != 2 || len outline <= 10 || len outline > 320) {
            return nil;
        }
        return ref PairedInk(slot, revision, event.first, event.second, 0, len outline, outline);
    }
    if (int bytes[start] == 't') {
        start++;
        width = 11;
    }
    payload := len bytes - start;
    if (payload <= 0 || payload % width != 0) {
        return nil;
    }
    if (payload > width * (count - offset)) {
        return nil;
    }
    if (offset == 0) {
        stroke = ref PairedInk(slot, revision, event.first, event.second, width, 0, array[width * count] of byte);
    }
    if (stroke == nil || slot != stroke.slot || revision != stroke.revision ||
        event.first != stroke.x || event.second != stroke.y ||
        width != stroke.width || width * count != len stroke.points || width * offset != stroke.used) {
        return nil;
    }
    stroke.points[stroke.used:] = bytes[start:];
    stroke.used += payload;
    return stroke;
}
