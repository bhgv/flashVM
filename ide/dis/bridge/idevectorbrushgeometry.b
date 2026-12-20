# Copyright (c) 2026 bhgv
# EN: Construct rounded brush contours in page coordinates for straight strokes.
# RU: Строить скруглённые контуры прямых мазков в координатах листа.


# EN: Join two perpendicular radius vectors by one cubic quarter arc. The
# coordinates are in-page after the caller's bounds check. Return a copied node.
# RU: Соединить два перпендикулярных радиуса кубической четвертью окружности.
# Координаты проверены вызывающим кодом. Вернуть скопированный узел.
brusharc(center: Point, ax, ay, bx, by: real): Node
{
    k := 0.5522847498307936;
    cx := real center.x;
    cy := real center.y;
    return Node(Cubic, int (cx+bx), int (cy+by),
        int (cx+ax+k*bx), int (cy+ay+k*by),
        int (cx+bx+k*ax), int (cy+by+k*ay));
}


# EN: Return a closed capsule or four-arc dot for a borrowed straight stroke.
# Collinear reversals extend the same capsule. Return nil for turns, a nib
# below integer curve resolution, or page clipping. No mutable state is shared.
# RU: Вернуть замкнутую капсулу или точку из четырёх дуг для прямого мазка.
# Обратное движение вдоль линии расширяет ту же капсулу. Повороты, слишком
# мелкие отпечатки и обрезка по листу дают nil. Общее состояние отсутствует.
brushcapsule(stroke: ref Shape, work: ref Work): array of Node
{
    if (stroke.width < 2 || len stroke.nodes < 2) {
        return nil;
    }
    path := stroke.nodes;
    first := Point(path[0].x, path[0].y);
    dx := path[1].x - first.x;
    dy := path[1].y - first.y;
    left := first;
    right := first;
    lo := 0;
    hi := 0;
    for (i := 1; i < len path; i++) {
        if (i % 128 == 0) {
            checkwork(work);
        }
        if (path[i].verb != Segment) {
            return nil;
        }
        x := path[i].x - first.x;
        y := path[i].y - first.y;
        if (x*dy != y*dx) {
            return nil;
        }
        along := x*dx + y*dy;
        if (along < lo) {
            lo = along;
            left = Point(path[i].x, path[i].y);
        }
        if (along > hi) {
            hi = along;
            right = Point(path[i].x, path[i].y);
        }
    }
    return brushround(left, right, stroke.width);
}


# EN: Build capsule sides and four tangent caps between copied endpoints.
# No control polygon point may leave the document page. Nil requests clipping.
# RU: Построить стороны капсулы и четыре касательные дуги по концам штриха.
# Все управляющие точки лежат в пределах листа. Nil требует обрезки.
brushround(left, right: Point, diameter: int): array of Node
{
    return brushroundclip(left, right, diameter, 0);
}


# EN: Build a capsule and constrain its control polygon to the page if clip
# is set. Exact clipping is attempted by brushunion before this fallback.
# RU: Построить капсулу и при clip ограничить её управляющие точки листом.
# Перед этим запасным способом brushunion пробует точное отсечение.
brushroundclip(left, right: Point, diameter, clip: int): array of Node
{
    radius := real diameter / 2.0;
    bound := (diameter + 1) / 2;
    outside := !pointok(left.x-bound, left.y-bound) || !pointok(right.x-bound, right.y-bound) ||
        !pointok(left.x+bound, left.y+bound) || !pointok(right.x+bound, right.y+bound);
    if (outside && !clip) {
        return nil;
    }
    dx := right.x-left.x;
    dy := right.y-left.y;
    tx := radius;
    ty := 0.0;
    moved := dx != 0 || dy != 0;
    if (moved) {
        math := load Math Math->PATH;
        if (math == nil) {
            return nil;
        }
        scale := radius / math->sqrt(real (dx*dx+dy*dy));
        tx = real dx * scale;
        ty = real dy * scale;
    }
    nx := ty;
    ny := -tx;
    # Limbo's real-to-int conversion rounds to nearest. A half-subpixel
    # nib remains an integer SVG geometry, just like other tools.
    nodes := array[6+2*moved] of Node;
    nodes[0] = Node(Move, int (real left.x+nx), int (real left.y+ny), 0, 0, 0, 0);
    at := 1;
    if (moved) {
        nodes[at++] = Node(Segment, int (real right.x+nx), int (real right.y+ny), 0, 0, 0, 0);
    }
    nodes[at++] = brusharc(right, nx, ny, tx, ty);
    nodes[at++] = brusharc(right, tx, ty, -nx, -ny);
    if (moved) {
        nodes[at++] = Node(Segment, int (real left.x-nx), int (real left.y-ny), 0, 0, 0, 0);
    }
    nodes[at++] = brusharc(left, -nx, -ny, -tx, -ty);
    nodes[at++] = brusharc(left, -tx, -ty, nx, ny);
    nodes[at] = Node(Close, 0, 0, 0, 0, 0, 0);
    if (outside) {
        for (i := 0; i < at; i++) {
            n := nodes[i];
            nodes[i] = Node(n.verb, brushclamp(n.x, 1000), brushclamp(n.y, 600),
                brushclamp(n.cx, 1000), brushclamp(n.cy, 600),
                brushclamp(n.c2x, 1000), brushclamp(n.c2y, 600));
        }
    }
    return nodes;
}


# EN: Use a one-unit band where integer SVG coordinates cannot represent a
# diagonal half-unit radius. Keep the same winding as ordinary capsules.
# RU: Провести полосу в одну единицу, когда целые координаты SVG не могут
# передать диагональный радиус в пол-единицы. Сохранить направление обхода.
brushthin(a, b: Point): array of Node
{
    if (brushequal(a, b)) {
        x := brushclamp(a.x, 999);
        y := brushclamp(a.y, 599);
        return figure(Rectangle, Point(x, y), Point(x+1, y+1));
    }
    dx := b.x-a.x;
    dy := b.y-a.y;
    shift := Point(0, 1);
    if (dx*dx >= dy*dy) {
        if (a.y == 600 || b.y == 600) {
            shift.y = -1;
        }
        # A diagonal can join opposite boundaries. Offset along its longer
        # axis in that case, preserving a nonzero interior along the page.
        if (a.y+shift.y < 0 || b.y+shift.y < 0) {
            shift = Point(1, 0);
        }
    } else {
        shift = Point(1, 0);
    }
    if (shift.x && (a.x == 1000 || b.x == 1000)) {
        shift.x = -1;
    }
    c := Point(brushclamp(b.x+shift.x, 1000), brushclamp(b.y+shift.y, 600));
    d := Point(brushclamp(a.x+shift.x, 1000), brushclamp(a.y+shift.y, 600));
    if (dx*shift.y-dy*shift.x < 0) {
        (a, b) = (b, a);
        (c, d) = (d, c);
    }
    return array[] of {Node(Move, a.x, a.y, 0, 0, 0, 0), Node(Segment, b.x, b.y, 0, 0, 0, 0),
        Node(Segment, c.x, c.y, 0, 0, 0, 0), Node(Segment, d.x, d.y, 0, 0, 0, 0),
        Node(Close, 0, 0, 0, 0, 0, 0)};
}


# EN: Return the convex hull of two page-aligned square stamps. Endpoints
# are copied, and page-clamped sides keep the positive sweep winding.
# RU: Вернуть выпуклую оболочку двух квадратных отпечатков. Концы
# копируются, ограничение страницей сохраняет направление обхода.
brushsquare(a, b: Point, width: int): array of Node
{
    if (brushless(b, a)) {
        (a, b) = (b, a);
    }
    lo := width/2;
    hi := width-lo;
    ax := brushclamp(a.x-lo, 1000);
    ay := brushclamp(a.y-lo, 600);
    ar := brushclamp(a.x+hi, 1000);
    ab := brushclamp(a.y+hi, 600);
    bx := brushclamp(b.x-lo, 1000);
    by := brushclamp(b.y-lo, 600);
    br := brushclamp(b.x+hi, 1000);
    bb := brushclamp(b.y+hi, 600);
    if (ax == ar) {
        ax--;
    }
    if (ay == ab) {
        ay--;
    }
    if (bx == br) {
        bx--;
    }
    if (by == bb) {
        by--;
    }
    points: array of Point;
    if (a.y <= b.y) {
        points = array[] of {Point(ax, ay), Point(ar, ay), Point(br, by),
            Point(br, bb), Point(bx, bb), Point(ax, ab)};
    } else {
        points = array[] of {Point(ax, ay), Point(bx, by), Point(br, by),
            Point(br, bb), Point(ar, ab), Point(ax, ab)};
    }
    result := array[7] of Node;
    count := 0;
    for (i := 0; i < len points; i++) {
        p := points[i];
        if (i == 0 || !brushequal(p, points[i-1])) {
            verb := Segment;
            if (i == 0) {
                verb = Move;
            }
            result[count++] = Node(verb, p.x, p.y, 0, 0, 0, 0);
        }
    }
    result[count++] = Node(Close, 0, 0, 0, 0, 0, 0);
    return result[:count];
}
