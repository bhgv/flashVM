# Copyright (c) 2026 bhgv
# EN: Convert SVG path grammar to bounded editable compound paths.
# RU: Преобразовывать команды SVG в ограниченные редактируемые подконтуры.

SvgPath: adt {
    nodes: array of Node; # Output buffer owned by this import.
    used: int;            # Initialized command count.
    matrix: SvgMatrix;    # Transform from SVG coordinates to editor coordinates.
};


# EN: Append one checked path command with its applicable control points.
# RU: Добавить проверенную команду с нужными управляющими точками.
svgappend(path: ref SvgPath, verb: int, endpoint, first, last: SvgPoint, r: ref Reader)
{
    if (path.used == len path.nodes) {
        r.bad = 1;
        return;
    }
    p := Point(0, 0);
    a := p;
    b := p;
    if (verb != Close) {
        p = svgproject(endpoint, path.matrix, r);
    }
    if (verb == Quadratic || verb == Cubic) {
        a = svgproject(first, path.matrix, r);
    }
    if (verb == Cubic) {
        b = svgproject(last, path.matrix, r);
    }
    path.nodes[path.used++] = Node(verb, p.x, p.y, a.x, a.y, b.x, b.y);
}


# EN: Read a pair relative to the supplied origin.
# RU: Прочитать пару координат относительно заданного начала.
svgpair(r: ref Reader, origin: SvgPoint): SvgPoint
{
    x := svgreal(r);
    y := svgreal(r);
    return SvgPoint(origin.x+x, origin.y+y);
}


# EN: Read a one-character sweep or large-arc flag.
# RU: Прочитать односимвольный флаг направления или размера дуги.
svgarcflag(r: ref Reader): int
{
    svgseparator(r);
    if (r.at == len r.text || (r.text[r.at] != '0' && r.text[r.at] != '1')) {
        r.bad = 1;
        return 0;
    }
    return r.text[r.at++]-'0';
}


# EN: Decode explicit and repeated path commands, including relative forms,
# smooth controls and arcs. Return nil for a malformed or unrepresentable path.
# RU: Разобрать явные, повторные и относительные команды, гладкие стыки и дуги.
# Вернуть nil для неверного либо непредставимого пути.
svgreadpath(text: string, matrix: SvgMatrix, math: Math, parent: ref Reader): array of Node
{
    r := ref Reader(text, 0, 0);
    path := ref SvgPath(array[MaxNodes] of Node, 0, matrix);
    verb := 0;
    preceding := 0;
    drawn := 0;
    open := 0;
    zero := SvgPoint(0.0, 0.0);
    current := zero;
    start := zero;
    control := zero;
    for (;;) {
        svgseparator(r);
        if (r.bad || r.at == len text) {
            break;
        }
        c := text[r.at];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
            verb = c;
            r.at++;
        }
        relative := verb >= 'a' && verb <= 'z';
        op := verb;
        origin := zero;
        if (relative) {
            op -= 'a'-'A';
            origin = current;
        }
        if (!path.used && op != 'M') {
            r.bad = 1;
            break;
        }
        if (!open && path.used && op != 'M' && op != 'Z') {
            svgappend(path, Move, current, zero, zero, r);
            start = current;
            open = 1;
        }
        if (op == 'M') {
            current = svgpair(r, origin);
            start = current;
            svgappend(path, Move, current, zero, zero, r);
            verb = 'L'+relative*('a'-'A');
            open = 1;
        } else if (op == 'Z' && open) {
            svgappend(path, Close, zero, zero, zero, r);
            current = start;
            open = 0;
            verb = 0;
        } else if (op == 'H' || op == 'V' || op == 'L') {
            if (op == 'H') {
                current.x = svgreal(r)+origin.x;
            } else if (op == 'V') {
                current.y = svgreal(r)+origin.y;
            } else {
                current = svgpair(r, origin);
            }
            svgappend(path, Segment, current, zero, zero, r);
            drawn = 1;
        } else if (op == 'Q' || op == 'T') {
            if (op == 'Q') {
                control = svgpair(r, origin);
            } else if (preceding == 'Q' || preceding == 'T') {
                control = SvgPoint(2.0*current.x-control.x, 2.0*current.y-control.y);
            } else {
                control = current;
            }
            current = svgpair(r, origin);
            svgappend(path, Quadratic, current, control, zero, r);
            drawn = 1;
        } else if (op == 'C' || op == 'S') {
            first := current;
            if (op == 'C') {
                first = svgpair(r, origin);
            } else if (preceding == 'C' || preceding == 'S') {
                first = SvgPoint(2.0*current.x-control.x, 2.0*current.y-control.y);
            }
            control = svgpair(r, origin);
            current = svgpair(r, origin);
            svgappend(path, Cubic, current, first, control, r);
            drawn = 1;
        } else if (op == 'A') {
            rx := svgreal(r);
            ry := svgreal(r);
            rotation := svgreal(r);
            large := svgarcflag(r);
            sweep := svgarcflag(r);
            finish := svgpair(r, origin);
            svgarc(path, current, finish, SvgPoint(rx, ry), rotation, large, sweep, math, r);
            current = finish;
            drawn = 1;
        } else {
            r.bad = 1;
        }
        preceding = op;
    }
    if (r.bad || !drawn || path.used < 2) {
        parent.bad = 1;
        return nil;
    }
    return path.nodes[0:path.used];
}
