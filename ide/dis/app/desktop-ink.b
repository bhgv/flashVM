# Copyright (c) 2026 bhgv
# EN: Receive a released stroke or figure endpoints as ordered, bounded pieces of copied data.
# RU: Принять отсчёты штриха или крайние точки фигуры упорядоченными фрагментами скопированных данных.


# EN: Assembly lives only in the desktop's input turn, for one view ticket.
# RU: Буфер принадлежит текущему циклу ввода рабочего стола и одному билету.
PairedInk: adt
{
    slot: int; # Stable vector pane 1..8.
    revision: int; # Source revision from its vector declaration.
    x: int; # Window pixel of the initial press, or pane generation for an explicit saved outline.
    y: int; # Initial press pixel or saved brush token / Пиксель нажатия или идентификатор мазка.
    mode: int; # Document-side point encoding and node selection mode.
    width: int; # Bytes per sample. One carries an ASCII outline byte.
    used: int; # Number of bytes already accepted.
    points: array of byte; # Immutable packed points when complete.
};


# EN: Append a fragment for the current ticket. Payload is eight hex digits
# each for pane, revision, sample offset and total. Optional 't' adds six
# elapsed-time digits to each five-digit point. Marker 'v' counts ASCII bytes
# of one fitted path instead of samples. Marker 'c' counts the scoped Pencil
# draft bytes, including the frame, layer and line or dot discriminator.
# Marker 'j' is the fitted brush with its copied exposure and color.
# Marker 'm' extends node selection.
# The current input turn owns the assembly.
# RU: Добавить фрагмент текущего билета. Панель, ревизия, смещение и число
# точек задаются по восемь шестнадцатеричных цифр. Маркер 't' добавляет шесть
# цифр времени к пяти цифрам каждой точки. Маркер 'v' считает байты ASCII
# готового контура вместо отсчётов. Маркер 'c' считает байты черновика
# карандаша, включая кадр, слой и признак линии или точки.
# Маркер 'j' передаёт готовый мазок с экспозицией и цветом.
# Маркер 'm' меняет выделение узлов.
# Буфер принадлежит текущему циклу ввода.
appendink(codec: Uibridge, event: ref Uibridge->Message, ticket: int,
          stroke: ref PairedInk): ref PairedInk
{
    bytes := array of byte event.text;
    start := 32;
    width := 5;
    mode := Idedeskpane->StrokePoints;
    if (event.flags != ticket || len bytes <= start) {
        return nil;
    }
    (slotok, slot) := codec->parseword(bytes, 0);
    (revisionok, revision) := codec->parseword(bytes, 8);
    (offsetok, offset) := codec->parseword(bytes, 16);
    (countok, count) := codec->parseword(bytes, 24);
    if (!slotok || !revisionok || !offsetok || !countok || slot < 1 || slot > Idedesktop->MaxWindows ||
        revision < 0 || count < 2 || offset < 0 || offset > count) {
        return nil;
    }
    limit := Idevector->MaxNodes;
    if (int bytes[start] == 'v' || int bytes[start] == 'q' || int bytes[start] == 'g' ||
        int bytes[start] == 'f' || int bytes[start] == 'h' || int bytes[start] == 'c' || int bytes[start] == 'j') {
        start++;
        width = 1;
        mode = Idedeskpane->StrokeOutline;
        case int bytes[start-1] {
        'q' => mode = Idedeskpane->StrokePath;
        'g' => mode = Idedeskpane->StrokeLocalOutline;
        'h' => mode = Idedeskpane->StrokeSavedOutline;
        'f' => mode = Idedeskpane->StrokeFigure;
        'c' => mode = Idedeskpane->StrokePencil;
        'j' => mode = Idedeskpane->StrokeSceneBrush;
        }
        limit *= 32; # One cubic verb and six bounded decimal coordinates.
        if (mode == Idedeskpane->StrokeSceneBrush) {
            limit += 16 + 8 * (Idevector->MaxObjectId + 10);
        } else if (mode == Idedeskpane->StrokeSavedOutline) {
            limit = Idevector->MaxNodes * 40 + 14; # Exact topology and optional join digits / команды и типы узлов.
        }
    } else if (int bytes[start] == 's' || int bytes[start] == 'w') {
        if (count != 2) {
            return nil;
        }
        mode = Idedeskpane->StrokeSelect;
        if (int bytes[start++] == 'w') {
            mode = Idedeskpane->StrokeWhole;
        }
        limit = 2;
    } else if (int bytes[start] == 'b') {
        start++;
        mode = Idedeskpane->StrokeBrush;
    } else if (int bytes[start] == 't') {
        start++;
        width = 11;
        mode = Idedeskpane->StrokeTimed;
    } else if (int bytes[start] == 'p') {
        if (count != 3) {
            return nil;
        }
        start++;
        mode = Idedeskpane->StrokePivot;
        limit = 3;
    } else if (int bytes[start] == 'm') {
        start++;
        mode = Idedeskpane->StrokeExtend;
        limit = 2;
    }
    if (count > limit) {
        return nil;
    }
    payload := len bytes - start;
    if (payload <= 0 || payload % width != 0) {
        return nil;
    }
    if (payload > width * (count - offset)) {
        return nil;
    }
    if (offset == 0) {
        stroke = ref PairedInk(slot, revision, event.first, event.second, mode, width, 0, array[width * count] of byte);
    }
    if (stroke == nil || slot != stroke.slot || revision != stroke.revision ||
        event.first != stroke.x || event.second != stroke.y ||
        mode != stroke.mode || width != stroke.width || width * count != len stroke.points || width * offset != stroke.used) {
        return nil;
    }
    stroke.points[stroke.used:] = bytes[start:];
    stroke.used += payload;
    return stroke;
}


# EN: Append one ticket-checked ASCII fragment. Continue reading until the last
# packet (3), then submit the complete path or an explicit invalid field.
# RU: Принять фрагмент ASCII с проверенным билетом. До последнего пакета (3)
# читать дальше, затем передать целый путь или явно ошибочное поле.
appendgeometry(desktop: ref DesktopState, event: ref Uibridge->Message): int
{
    data := array of byte event.text;
    if (event.second == 0) {
        desktop.geometrybytes = array[Idevector->MaxNodes*40+8] of byte;
        desktop.geometryused = 0;
    }
    if (desktop.geometrybytes == nil || event.second != desktop.geometryused ||
        len data == 0 || len data > len desktop.geometrybytes-desktop.geometryused) {
        desktop.geometrybytes = nil;
    } else {
        desktop.geometrybytes[desktop.geometryused:] = data;
        desktop.geometryused += len data;
    }
    if (event.first == 2) {
        return 1;
    }
    event.text = "";
    if (desktop.geometrybytes != nil) {
        event.text = string desktop.geometrybytes[:desktop.geometryused];
    }
    desktop.geometrybytes = nil;
    event.first = 0;
    event.second = 0;
    return 0;
}
