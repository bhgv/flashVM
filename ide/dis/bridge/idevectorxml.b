# Copyright (c) 2026 bhgv
# EN: Scan bounded SVG tags, attributes and absolute path commands.
# RU: Разбирать ограниченные теги, атрибуты SVG и абсолютные команды контуров.


# Private bounded lexical cursor; SVG is a data format, not a language compiler.
# Errors are sticky and parsing never executes script, loads entities or does I/O.
Reader: adt {
    text: string; # Borrowed immutable input.
    at: int; # Next scalar offset.
    bad: int; # Sticky malformed/unsupported-input marker.
};


# EN: Scan absolute path data as ASCII bytes, with a separate sticky error.
# RU: Читать данные абсолютного контура как байты ASCII с отдельным признаком ошибки.
PathReader: adt {
    bytes: array of byte; # EN/RU: Immutable encoded path / неизменяемые байты контура.
    at: int;              # EN/RU: Next byte position / позиция следующего байта.
    bad: int;             # EN/RU: Invalid path flag / признак ошибочного контура.
};


# Skip only XML/number-list whitespace, not arbitrary control characters.
space(r: ref Reader)
{
    while (r.at < len r.text && (r.text[r.at] == ' ' || r.text[r.at] == '\t' ||
           r.text[r.at] == '\r' || r.text[r.at] == '\n')) {
        r.at++;
    }
}


# Skip inter-element XML whitespace/comments only. Comment contents are discarded
# as non-rendering metadata; internal double hyphens, invalid scalars and missing
# terminators reject the document. This helper is never used inside path data.
xmlspace(r: ref Reader)
{
    for (;;) {
        space(r);
        if (r.bad || r.at + 4 > len r.text || r.text[r.at:r.at+4] != "<!--") {
            return;
        }
        r.at += 4;
        ended := 0;
        while (r.at < len r.text) {
            if (r.at + 2 <= len r.text && r.text[r.at:r.at+2] == "--") {
                if (r.at + 3 <= len r.text && r.text[r.at+2] == '>') {
                    r.at += 3;
                    ended = 1;
                } else {
                    r.bad = 1;
                }
                break;
            }
            c := r.text[r.at++];
            if (c < 0 || c > 16r10ffff || (c >= 16rd800 && c <= 16rdfff) ||
                (c < 32 && c != '\t' && c != '\r' && c != '\n')) {
                r.bad = 1;
                break;
            }
        }
        if (!ended || r.bad) {
            r.bad = 1;
            return;
        }
    }
}


# Read an exactly representable unsigned integer up to limit. A decimal suffix is
# admitted only when every fractional digit is zero; no rounding/truncation,
# exponent, units or nonzero fractional geometry is accepted.
boundednumber(r: ref Reader, limit: int): int
{
    space(r);
    start := r.at;
    value := 0;
    while (r.at < len r.text && r.text[r.at] >= '0' && r.text[r.at] <= '9') {
        value = value * 10 + r.text[r.at++] - '0';
        if (value > limit) {
            r.bad = 1;
            return 0;
        }
    }
    if (r.at == start) {
        r.bad = 1;
    }
    if (r.at < len r.text && r.text[r.at] == '.') {
        r.at++;
        fraction := r.at;
        while (r.at < len r.text && r.text[r.at] >= '0' && r.text[r.at] <= '9') {
            if (r.text[r.at] != '0') {
                r.bad = 1;
            }
            r.at++;
        }
        if (fraction == r.at) {
            r.bad = 1;
        }
    }
    return value;
}


# EN: Keep the unsigned bound for non-coordinate metadata.
# RU: Сохранить беззнаковый предел для метаданных координатного формата.
number(r: ref Reader): int
{
    return boundednumber(r, 4096);
}


# EN: Return the first byte at or after at outside XML numeric whitespace.
# RU: Вернуть позицию первого непробельного байта начиная с at.
pathspace(bytes: array of byte, at: int): int
{
    end := len bytes;
    while (at < end) {
        c := int bytes[at];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
            break;
        }
        at++;
    }
    return at;
}


# EN: Read an exact signed coordinate before its per-axis check. Commit the
# scalar cursor once, and retain the sticky failure for rejected input.
# RU: Прочитать точную знаковую координату до проверки оси. Записать позицию
# один раз и сохранить признак ошибки при неверном вводе.
pathcoordinate(r: ref PathReader): int
{
    if (r.bad) {
        return 0;
    }
    bytes := r.bytes;
    end := len bytes;
    at := pathspace(bytes, r.at);
    sign := 1;
    if (at < end && int bytes[at] == '-') {
        sign = -1;
        at = pathspace(bytes, at+1);
    }
    first := at;
    value := 0;
    while (at < end) {
        digit := int bytes[at] - '0';
        if (digit < 0 || digit > 9) {
            break;
        }
        value = value * 10 + digit;
        if (value > 5000) {
            r.bad = 1;
            return 0;
        }
        at++;
    }
    if (at == first) {
        r.bad = 1;
        return 0;
    }
    if (at < end && int bytes[at] == '.') {
        first = ++at;
        while (at < end && int bytes[at] == '0') {
            at++;
        }
        if (at == first || (at < end && int bytes[at] >= '1' && int bytes[at] <= '9')) {
            r.bad = 1;
        }
    }
    r.at = at;
    return sign * value;
}


# Parse an entire integer attribute, preserving a sticky failure in the parent.
integer(value: string, parent: ref Reader): int
{
    r := ref Reader(value, 0, 0);
    n := number(r);
    space(r);
    if (r.bad || r.at != len value) {
        parent.bad = 1;
    }
    return n;
}


# Read one plain XML name. Names are bounded; namespaces/styles are not resolved.
name(r: ref Reader): string
{
    start := r.at;
    while (r.at < len r.text) {
        c := r.text[r.at];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == ':')) {
            break;
        }
        r.at++;
    }
    if (start == r.at || r.at - start > 32) {
        r.bad = 1;
    }
    return r.text[start:r.at];
}


# Read a strict start/self-close/end tag and at most16 unique quoted attributes.
# Return tag name (end tags begin '/'), name/value pairs and self-close flag.
# Unknown constructs/entities are rejected before any document publication.
tag(r: ref Reader): (string, array of string, int)
{
    xmlspace(r);
    attrs := array[32] of string;
    count := 0;
    if (r.at >= len r.text || r.text[r.at++] != '<') {
        r.bad = 1;
        return ("", nil, 0);
    }
    ending := "";
    if (r.at < len r.text && (r.text[r.at] == '/' || r.text[r.at] == '?')) {
        ending = r.text[r.at:r.at+1];
        r.at++;
    }
    label := ending + name(r);
    for (;;) {
        before := r.at;
        space(r);
        if (r.bad || r.at >= len r.text) {
            r.bad = 1;
            return ("", nil, 0);
        }
        if (r.text[r.at] == '>') {
            r.at++;
            return (label, attrs[0:count], 0);
        }
        if (r.text[r.at] == '?' && ending == "?" && r.at + 1 < len r.text && r.text[r.at+1] == '>') {
            r.at += 2;
            return (label, attrs[0:count], 1);
        }
        if (r.text[r.at] == '/' && ending == "" && r.at + 1 < len r.text && r.text[r.at+1] == '>') {
            r.at += 2;
            return (label, attrs[0:count], 1);
        }
        if (ending == "/" || before == r.at || count == len attrs) {
            r.bad = 1;
            return ("", nil, 0);
        }
        key := name(r);
        for (i := 0; i < count; i += 2) {
            if (attrs[i] == key) {
                r.bad = 1;
            }
        }
        space(r);
        if (r.bad || r.at >= len r.text || r.text[r.at++] != '=') {
            r.bad = 1;
            return ("", nil, 0);
        }
        space(r);
        if (r.at >= len r.text || (r.text[r.at] != '\"' && r.text[r.at] != '\'')) {
            r.bad = 1;
            return ("", nil, 0);
        }
        quote := r.text[r.at++];
        start := r.at;
        while (r.at < len r.text && r.text[r.at] != quote) {
            c := r.text[r.at++];
            if (c == '&' || c == '<' || c == '>' || c == 0 || r.at - start > MaxSVG) {
                r.bad = 1;
                return ("", nil, 0);
            }
        }
        if (r.at == len r.text) {
            r.bad = 1;
            return ("", nil, 0);
        }
        attrs[count++] = key;
        attrs[count++] = r.text[start:r.at++];
    }
}


# Return one unique parsed attribute or a caller-supplied default value.
attribute(attrs: array of string, key, fallback: string): string
{
    for (i := 0; i < len attrs; i += 2) {
        if (attrs[i] == key) {
            return attrs[i+1];
        }
    }
    return fallback;
}


# Admit RGB24 syntax only, with no CSS/style or colour normalization side effects.
colour(value: string, r: ref Reader): int
{
    if (len value != 7 || value[0] != '#') {
        r.bad = 1;
        return 0;
    }
    result := 0;
    for (i := 1; i < len value; i++) {
        c := value[i];
        digit := -1;
        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            digit = c - 'a' + 10;
        } else if (c >= 'A' && c <= 'F') {
            digit = c - 'A' + 10;
        }
        if (digit < 0) {
            r.bad = 1;
            return 0;
        }
        result = result * 16 + digit;
    }
    return result;
}


# EN: Read copied absolute M/L/Q/C/Z commands in order, retaining every open
# or closed subpath. Return nil and set the parent's error on invalid geometry.
# RU: Прочитать абсолютные команды M/L/Q/C/Z, сохраняя открытые и замкнутые
# подконтуры. При неверной геометрии вернуть nil и пометить ошибку родителя.
pathdata(text: string, parent: ref Reader): array of Node
{
    # EN: Convert once before scanning the ASCII grammar on the document owner.
    # RU: Один раз преобразовать вход и разобрать грамматику ASCII у владельца документа.
    bytes := array of byte text;
    r := ref PathReader(bytes, 0, 0);
    nodes := array[64] of Node;
    count := 0;
    open := 0;
    drawn := 0;
    for (;;) {
        if (r.bad) {
            break;
        }
        r.at = pathspace(bytes, r.at);
        if (r.at == len bytes) {
            break;
        }
        if (count == MaxNodes) {
            r.bad = 1;
            break;
        }
        op := int bytes[r.at++];
        verb := Segment;
        x := 0;
        y := 0;
        cx := 0;
        cy := 0;
        c2x := 0;
        c2y := 0;
        if (op == 'Z' && open) {
            verb = Close;
            open = 0;
        } else if (op == 'M' || (open && (op == 'L' || op == 'Q' || op == 'C'))) {
            if (op == 'M') {
                verb = Move;
                open = 1;
            } else {
                drawn = 1;
            }
            if (op == 'Q' || op == 'C') {
                verb = Quadratic;
                cx = pathcoordinate(r);
                cy = pathcoordinate(r);
            }
            if (op == 'C') {
                verb = Cubic;
                c2x = pathcoordinate(r);
                c2y = pathcoordinate(r);
            }
            x = pathcoordinate(r);
            y = pathcoordinate(r);
            if (!workspacepoint(x, y) || !workspacepoint(cx, cy) || !workspacepoint(c2x, c2y)) {
                r.bad = 1;
            }
        } else {
            r.bad = 1;
        }
        if (count == len nodes) {
            grown := array[2*count] of Node;
            grown[0:] = nodes;
            nodes = grown;
        }
        nodes[count++] = Node(verb, x, y, cx, cy, c2x, c2y);
    }
    if (r.bad || !drawn) {
        parent.bad = 1;
        return nil;
    }
    return nodes[0:count];
}


# Admit only the fixed logical canvas, allowing harmless numeric whitespace and
# zero fractional suffixes. No scaling or lossy coordinate conversion occurs.
canvasbox(text: string, parent: ref Reader): int
{
    r := ref Reader(text, 0, 0);
    x := number(r);
    y := number(r);
    wide := number(r);
    high := number(r);
    space(r);
    if (r.bad || r.at != len text || x != 0 || y != 0 || wide != 1000 || high != 600) {
        parent.bad = 1;
        return 0;
    }
    return 1;
}
