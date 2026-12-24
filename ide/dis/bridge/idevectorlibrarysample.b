# Copyright (c) 2026 bhgv
# EN: Sample the source exposure without flattening its library instances.
# RU: Копировать текущую экспозицию, сохраняя ссылки на библиотеку.

# EN: Copy the checked source key, sampling motion and shape tweens as in preview.
# RU: Скопировать проверенный ключ с интерполяцией движения и формы как при просмотре.
samplelibrarykey(rows: string, first, body, tail, frame: int): string
{
    sys := load Sys Sys->PATH;
    (n, key) := sys->tokenize(rows[first:body], "|\n");
    start := int hd tl key;
    if (n != 3 || start == frame || tail >= len rows || rows[tail] != 'K') {
        return rows[body:tail];
    }
    flags := int hd tl tl key;
    if (!(flags & 5)) {
        return rows[body:tail];
    }
    after := librarylineend(rows, tail);
    (nil, next) := sys->tokenize(rows[tail:after], "|\n");
    phase := real (frame-start) / real (int hd tl next-start);
    end := after;
    while (end < len rows && (rows[end] == 'P' || rows[end] == '\n')) {
        end = librarylineend(rows, end);
    }
    (count, current) := sys->tokenize(rows[body:tail], "\n");
    (later, following) := sys->tokenize(rows[after:end], "\n");
    matches: list of string;
    for (; following != nil; following = tl following) {
        row := hd following;
        matches = row[2:] :: matches;
    }
    matches = scrubrows(matches);
    result := "";
    for (index := 0; current != nil; current = tl current) {
        row := hd current;
        (nil, fields) := sys->tokenize(row[2:], "|");
        match := tweenmatch(sys, fields, matches, index++, count == later);
        result += samplelibraryrow(sys, row, fields, match, flags, phase) + "\n";
    }
    return result;
}


# EN: Serialize a sampled contour or quad, retaining the instance name and clip timing.
# RU: Записать вычисленный контур или рамку, сохранив имя экземпляра и время клипа.
samplelibraryrow(sys: Sys, row: string, fields, match: list of string, flags: int, phase: real): string
{
    if (match == nil) {
        return row;
    }
    name := hd fields;
    slot := hd tl fields;
    if (slot == "0" && (flags & 4)) {
        art := scrubshape(sys, name, tl tl fields, nil);
        next := scrubshape(sys, name, tl tl match, nil);
        if (art != nil && next != nil) {
            return "P|" + name + "|0|" + clipstyle(sys, tweenshape(art, next, phase));
        }
    } else if (slot != "0" && (flags & 1)) {
        quad := scrubquad(fields, match, flags, phase, nil);
        if (quad != nil) {
            suffix := tl tl tl tl tl tl tl fields;
            offset := len row;
            for (rest := suffix; rest != nil; rest = tl rest) {
                offset -= len hd rest + 1;
            }
            old := hd tl tl tl tl tl tl fields;
            sampled := svggeometry(ref Shape(0, 0, 1, quad, nil, 0, nil, "", nil, nil));
            return row[:offset-len old] + sampled[:len sampled-1] + row[offset:];
        }
    }
    return row;
}
