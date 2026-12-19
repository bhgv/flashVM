# Copyright (c) 2026 bhgv
# EN: Sample checked motion and compatible vector shapes between authored keys.
# RU: Вычислять движение и совместимые векторные контуры между заданными ключами.


# EN: Find the same named placement, or the corresponding anonymous direct contour.
# RU: Найти то же именованное размещение или соответствующий безымянный контур.
tweenmatch(sys: Sys, before, following: list of string, index, positional: int): list of string
{
    name := hd before;
    slot := hd tl before;
    for (i := 0; following != nil; following = tl following) {
        (unused, fields) := sys->tokenize(hd following, "|");
        if (slot == hd tl fields && name == hd fields && (name != "~" || (slot == "0" && positional && i == index))) {
            return fields;
        }
        i++;
    }
    return nil;
}


# EN: Read a quad as center, angle, scale and shear without losing reflected geometry.
# RU: Разложить рамку на центр, угол, масштаб и скос, сохранив отражение.
tweenpose(math: Math, nodes: array of Node): (real, real, real, real, real, real)
{
    x := real nodes[0].x;
    y := real nodes[0].y;
    ux := real nodes[1].x - x;
    uy := real nodes[1].y - y;
    vx := real nodes[3].x - x;
    vy := real nodes[3].y - y;
    angle := math->atan2(uy, ux);
    co := math->cos(angle);
    si := math->sin(angle);
    return (x + (ux+vx)*0.5, y + (uy+vy)*0.5, angle, math->sqrt(ux*ux+uy*uy), vx*co+vy*si, vy*co-vx*si);
}


# EN: Interpolate two real values without rounding a partially sampled pose.
# RU: Интерполировать пару вещественных значений без округления промежуточного положения.
tweenlinear(left, right, phase: real): real
{
    return left + phase*(right-left);
}


# EN: Sample the shortest rotation and registration-compatible affine dimensions.
# RU: Вычислить кратчайший поворот и аффинные размеры с совместимой привязкой.
tweenplacement(before, after: array of Node, phase: real): array of Node
{
    math := load Math Math->PATH;
    if (math == nil) {
        return before;
    }
    (ax, ay, a, aw, askew, ah) := tweenpose(math, before);
    (bx, by, b, bw, bskew, bh) := tweenpose(math, after);
    delta := b - a;
    angle := a + phase*math->atan2(math->sin(delta), math->cos(delta));
    co := math->cos(angle);
    si := math->sin(angle);
    width := tweenlinear(aw, bw, phase);
    skew := tweenlinear(askew, bskew, phase);
    height := tweenlinear(ah, bh, phase);
    ux := width*co;
    uy := width*si;
    vx := skew*co - height*si;
    vy := skew*si + height*co;
    x := tweenlinear(ax, bx, phase) - (ux+vx)*0.5;
    y := tweenlinear(ay, by, phase) - (uy+vy)*0.5;
    return array[] of {
        Node(Move, int x, int y, 0, 0, 0, 0),
        Node(Segment, int (x+ux), int (y+uy), 0, 0, 0, 0),
        Node(Segment, int (x+ux+vx), int (y+uy+vy), 0, 0, 0, 0),
        Node(Segment, int (x+vx), int (y+vy), 0, 0, 0, 0),
        Node(Close, 0, 0, 0, 0, 0, 0)
    };
}


# EN: Round a sampled pair of logical coordinates or paint values.
# RU: Округлить вычисленную пару логических координат или параметров оформления.
tweenvalue(left, right: int, phase: real): int
{
    return int tweenlinear(real left, real right, phase);
}


# EN: Sample RGB channels independently, preserving the disabled-color sentinel.
# RU: Интерполировать каналы RGB независимо, сохраняя значение «нет цвета».
tweenrgb(left, right: int, phase: real): int
{
    if (left < 0 || right < 0) {
        return left;
    }
    red := tweenvalue(left >> 16, right >> 16, phase);
    green := tweenvalue((left >> 8) & 255, (right >> 8) & 255, phase);
    blue := tweenvalue(left & 255, right & 255, phase);
    return (red << 16) | (green << 8) | blue;
}


# EN: Check whether both borrowed paths can interpolate their controls directly.
# RU: Проверить возможность прямой интерполяции ручек переданных контуров.
tweencompatible(left, right: array of Node): int
{
    if (len left != len right) {
        return 0;
    }
    for (i := 0; i < len left; i++) {
        if (left[i].verb != right[i].verb) {
            return 0;
        }
    }
    return 1;
}


# EN: Interpolate path and paint, resampling unequal but corresponding subpaths.
# RU: Интерполировать путь и оформление, пересчитывая разные соответствующие подконтуры.
tweenshape(before, after: ref Shape, phase: real): ref Shape
{
    if (before.fill != after.fill) {
        return before;
    }
    nodes: array of Node;
    if (tweencompatible(before.nodes, after.nodes)) {
        nodes = array[len before.nodes] of Node;
        for (i := 0; i < len nodes; i++) {
            left := before.nodes[i];
            right := after.nodes[i];
            nodes[i] = Node(left.verb, tweenvalue(left.x, right.x, phase), tweenvalue(left.y, right.y, phase),
                tweenvalue(left.cx, right.cx, phase), tweenvalue(left.cy, right.cy, phase),
                tweenvalue(left.c2x, right.c2x, phase), tweenvalue(left.c2y, right.c2y, phase));
        }
    } else {
        nodes = tweenresample(before.nodes, after.nodes, phase);
        if (nodes == nil) {
            return before;
        }
    }
    mixed := ref *before;
    mixed.nodes = nodes;
    mixed.color = tweenrgb(before.color, after.color, phase);
    mixed.width = tweenvalue(before.width, after.width, phase);
    if (before.paint != nil && after.paint != nil) {
        mixed.paint = array[] of {
            tweenrgb(before.paint[0], after.paint[0], phase),
            tweenvalue(before.paint[1], after.paint[1], phase),
            tweenvalue(before.paint[2], after.paint[2], phase),
            tweenrgb(before.paint[3], after.paint[3], phase)
        };
    }
    return mixed;
}
