# Copyright (c) 2026 bhgv
# EN: Read bounded SVG numbers and compose affine import transforms.
# RU: Читать ограниченные числа SVG и составлять преобразования импорта.

SvgPoint: adt {
    x: real; # Unrounded horizontal coordinate.
    y: real; # Unrounded vertical coordinate.
};

SvgMatrix: adt {
    a: real; # X scale.
    b: real; # X contribution to Y.
    c: real; # Y contribution to X.
    d: real; # Y scale.
    x: real; # X translation.
    y: real; # Y translation.
};


# EN: Skip one optional separator between numeric SVG tokens.
# RU: Пропустить необязательный разделитель между числами SVG.
svgseparator(r: ref Reader)
{
    space(r);
    if (r.at < len r.text && r.text[r.at] == ',') {
        r.at++;
        space(r);
    }
}


# EN: Read one signed decimal with optional exponent. A private magnitude
# bound prevents non-finite arithmetic before the final logical coordinates.
# RU: Прочитать знаковое число с дробной частью и показателем. Ограничение
# величины защищает расчёты до перевода в логические координаты.
svgreal(r: ref Reader): real
{
    svgseparator(r);
    sign := 1.0;
    if (r.at < len r.text && (r.text[r.at] == '+' || r.text[r.at] == '-')) {
        if (r.text[r.at] == '-') {
            sign = -1.0;
        }
        r.at++;
    }
    value := 0.0;
    digits := 0;
    while (r.at < len r.text && r.text[r.at] >= '0' && r.text[r.at] <= '9') {
        value = value*10.0+real (r.text[r.at++]-'0');
        digits++;
        if (value > 1000000000.0) {
            r.bad = 1;
            return 0.0;
        }
    }
    if (r.at < len r.text && r.text[r.at] == '.') {
        r.at++;
        piece := 0.1;
        while (r.at < len r.text && r.text[r.at] >= '0' && r.text[r.at] <= '9') {
            value += piece*real (r.text[r.at++]-'0');
            piece *= 0.1;
            digits++;
        }
    }
    if (!digits) {
        r.bad = 1;
        return 0.0;
    }
    if (r.at < len r.text && (r.text[r.at] == 'e' || r.text[r.at] == 'E')) {
        r.at++;
        scale := 10.0;
        if (r.at < len r.text && (r.text[r.at] == '+' || r.text[r.at] == '-')) {
            if (r.text[r.at] == '-') {
                scale = 0.1;
            }
            r.at++;
        }
        start := r.at;
        exponent := 0;
        while (r.at < len r.text && r.text[r.at] >= '0' && r.text[r.at] <= '9') {
            exponent = 10*exponent + r.text[r.at++]-'0';
            if (exponent > 12) {
                r.bad = 1;
                return 0.0;
            }
        }
        if (r.at == start) {
            r.bad = 1;
            return 0.0;
        }
        for (i := 0; i < exponent; i++) {
            value *= scale;
        }
    }
    if (value > 1000000000.0) {
        r.bad = 1;
        return 0.0;
    }
    return value*sign;
}


# EN: Read an entire numeric attribute into a real coordinate.
# RU: Прочитать весь числовой атрибут в вещественную координату.
svgvalue(text: string, r: ref Reader): real
{
    token := ref Reader(text, 0, 0);
    value := svgreal(token);
    space(token);
    if (token.bad || token.at != len text) {
        r.bad = 1;
    }
    return value;
}


# EN: Compose outer(inner(point)) without modifying either operand.
# RU: Скомпоновать внешнее и внутреннее преобразования без изменения операндов.
svgcompose(outer, inner: SvgMatrix): SvgMatrix
{
    return SvgMatrix(outer.a*inner.a+outer.c*inner.b, outer.b*inner.a+outer.d*inner.b,
        outer.a*inner.c+outer.c*inner.d, outer.b*inner.c+outer.d*inner.d,
        outer.a*inner.x+outer.c*inner.y+outer.x, outer.b*inner.x+outer.d*inner.y+outer.y);
}


# EN: Resolve one balanced list of SVG transforms and multiply it into parent.
# RU: Прочитать список преобразований SVG и включить его в матрицу родителя.
svgtransform(text: string, parent: SvgMatrix, math: Math, r: ref Reader): SvgMatrix
{
    token := ref Reader(text, 0, 0);
    space(token);
    for (parts := 0; !token.bad && token.at < len text; parts++) {
        if (parts == 16) {
            token.bad = 1;
            break;
        }
        cmd := name(token);
        space(token);
        if (token.at >= len text || text[token.at++] != '(') {
            token.bad = 1;
            break;
        }
        args := array[6] of {* => 0.0};
        size := 0;
        space(token);
        while (!token.bad && token.at < len text && text[token.at] != ')') {
            if (size == len args) {
                token.bad = 1;
                break;
            }
            args[size++] = svgreal(token);
            space(token);
        }
        if (token.bad || token.at >= len text || text[token.at++] != ')') {
            token.bad = 1;
            break;
        }
        local := SvgMatrix(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);
        if (cmd == "matrix" && size == 6) {
            local = SvgMatrix(args[0], args[1], args[2], args[3], args[4], args[5]);
        } else if (cmd == "translate" && (size == 1 || size == 2)) {
            local.x = args[0];
            local.y = args[1];
        } else if (cmd == "scale" && (size == 1 || size == 2)) {
            local.a = local.d = args[0];
            if (size == 2) {
                local.d = args[1];
            }
        } else if (cmd == "rotate" && (size == 1 || size == 3)) {
            angle := args[0]*0.017453292519943295;
            a := math->cos(angle);
            b := math->sin(angle);
            local = SvgMatrix(a, b, -b, a, args[1]*(1.0-a)+args[2]*b, args[2]*(1.0-a)-args[1]*b);
        } else if ((cmd == "skewX" || cmd == "skewY") && size == 1) {
            angle := args[0]*0.017453292519943295;
            slope := math->sin(angle)/math->cos(angle);
            if (cmd == "skewX") {
                local.c = slope;
            } else {
                local.b = slope;
            }
        } else {
            token.bad = 1;
        }
        parent = svgcompose(parent, local);
        svgseparator(token);
    }
    if (token.bad) {
        r.bad = 1;
    }
    return parent;
}


# EN: Project and round one point only at admission to the editable model.
# RU: Преобразовать и округлить точку только при записи в модель редактора.
svgproject(p: SvgPoint, m: SvgMatrix, r: ref Reader): Point
{
    x := p.x*m.a+p.y*m.c+m.x;
    y := p.x*m.b+p.y*m.d+m.y;
    if (!(x >= -4000.5 && y >= -2400.5 && x <= 5000.5 && y <= 3000.5)) {
        r.bad = 1;
        return Point(0, 0);
    }
    return Point(int x, int y);
}
