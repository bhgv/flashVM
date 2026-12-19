# Copyright (c) 2026 bhgv
# EN: Match unlike key paths by distance along corresponding SVG subpaths.
# RU: Сопоставлять разные ключевые контуры по расстоянию вдоль подконтуров.


# EN: Find the exclusive bound of the subpath started by the borrowed Move.
# RU: Найти конец подконтура, начатого переданной командой Move.
tweenend(nodes: array of Node, start: int): int
{
    end := start + 1;
    while (end < len nodes && nodes[end].verb != Move && nodes[end-1].verb != Close) {
        end++;
    }
    return end;
}


# EN: Count intervals for one curved span using the AS2 chord subdivision rule.
# RU: Сосчитать отрезки кривой по правилу разбиения AS2.
tweensteps(math: Math, begin: Point, node: Node): int
{
    if (node.verb == Segment || node.verb == Close) {
        return 1;
    }
    bend := math->fabs(real (begin.x - 2*node.cx + node.x));
    vertical := math->fabs(real (begin.y - 2*node.cy + node.y));
    if (node.verb == Cubic) {
        bend = math->fabs(real (begin.x - 2*node.cx + node.c2x));
        other := math->fabs(real (node.cx - 2*node.c2x + node.x));
        if (other > bend) {
            bend = other;
        }
        vertical = math->fabs(real (begin.y - 2*node.cy + node.c2y));
        other = math->fabs(real (node.cy - 2*node.c2y + node.y));
        if (other > vertical) {
            vertical = other;
        }
    }
    if (vertical > bend) {
        bend = vertical;
    }
    count := int math->ceil(math->sqrt(2.0*bend));
    if (count < 1) {
        return 1;
    }
    if (count > 96) {
        return 96;
    }
    return count;
}


# EN: Flatten one borrowed subpath into copied points, including a closing edge.
# RU: Разбить переданный подконтур на копию точек, включая замыкающее ребро.
tweenpolyline(math: Math, nodes: array of Node, start, end: int): array of Point
{
    first := nodes[start];
    if (first.verb != Move || end - start < 2) {
        return nil;
    }
    initial := Point(first.x, first.y);
    current := initial;
    steps := array[end - start] of int;
    count := 1;
    for (i := start + 1; i < end; i++) {
        node := nodes[i];
        steps[i-start] = tweensteps(math, current, node);
        count += steps[i-start];
        current = Point(node.x, node.y);
    }
    points := array[count] of Point;
    points[0] = initial;
    used := 1;
    for (i = start + 1; i < end; i++) {
        node := nodes[i];
        size := steps[i-start];
        current = points[used-1];
        for (part := 1; part < size; part++) {
            points[used++] = curvepoint(current, node, part, size);
        }
        finish := Point(node.x, node.y);
        if (node.verb == Close) {
            finish = initial;
        }
        points[used++] = finish;
    }
    return points;
}


# EN: Sample copied points at equal length intervals and return signed winding.
# RU: Вычислить скопированные точки через равные интервалы длины и вернуть знак обхода.
tweensamples(math: Math, points: array of Point, size, closed: int): (array of CutPoint, real)
{
    if (len points < 2) {
        return (nil, 0.0);
    }
    distances := array[len points] of real;
    distances[0] = 0.0;
    area := 0.0;
    for (i := 1; i < len points; i++) {
        a := points[i-1];
        b := points[i];
        dx := real (b.x-a.x);
        dy := real (b.y-a.y);
        distances[i] = distances[i-1] + math->sqrt(dx*dx+dy*dy);
        area += real a.x*real b.y - real a.y*real b.x;
    }
    length := distances[len points-1];
    if (length <= 0.0) {
        return (nil, 0.0);
    }
    samples := array[size + !closed] of CutPoint;
    segment := 1;
    for (i = 0; i < size; i++) {
        target := length*real i/real size;
        while (segment < len points-1 && distances[segment] <= target) {
            segment++;
        }
        a := points[segment-1];
        b := points[segment];
        phase := (target-distances[segment-1])/(distances[segment]-distances[segment-1]);
        samples[i] = cutlerp(cutpoint(a.x, a.y), cutpoint(b.x, b.y), phase);
    }
    if (!closed) {
        tail := points[len points-1];
        samples[size] = cutpoint(tail.x, tail.y);
    }
    return (samples, area);
}


# EN: Align a closed sampled path with the nearest start and matching winding.
# RU: Совместить замкнутый подконтур по ближайшему началу и направлению обхода.
tweenoffset(anchor: CutPoint, samples: array of CutPoint): int
{
    offset := 0;
    vector := cutsub(samples[0], anchor);
    best := cutdot(vector, vector);
    for (i := 1; i < len samples; i++) {
        vector = cutsub(samples[i], anchor);
        distance := cutdot(vector, vector);
        if (distance < best) {
            best = distance;
            offset = i;
        }
    }
    return offset;
}


# EN: Sample corresponding open or closed subpaths into one bounded new path.
# Return nil when topology cannot be paired or the command budget is exceeded.
# RU: Вычислить соответствующие открытые или замкнутые подконтуры в ограниченный путь.
# Вернуть nil, если подконтуры несопоставимы или превышен лимит команд.
tweenresample(left, right: array of Node, phase: real): array of Node
{
    math := load Math Math->PATH;
    if (math == nil) {
        return nil;
    }
    nodes := array[MaxNodes] of Node;
    used := 0;
    i := 0;
    j := 0;
    while (i < len left && j < len right) {
        endleft := tweenend(left, i);
        endright := tweenend(right, j);
        closed := left[endleft-1].verb == Close;
        if (closed != (right[endright-1].verb == Close)) {
            return nil;
        }
        a := tweenpolyline(math, left, i, endleft);
        b := tweenpolyline(math, right, j, endright);
        size := len a - closed;
        if (size < len b - closed) {
            size = len b - closed;
        }
        size = brushclamp(size, 128);
        if (size < 16) {
            size = 16;
        }
        if (used + size + 1 > len nodes) {
            return nil;
        }
        (first, winding) := tweensamples(math, a, size, closed);
        (last, other) := tweensamples(math, b, size, closed);
        if (first == nil || last == nil) {
            return nil;
        }
        offset := 0;
        direction := 1;
        if (closed) {
            offset = tweenoffset(first[0], last);
            if (winding*other < 0.0) {
                direction = -1;
            }
        }
        verb := Move;
        for (sample := 0; sample < len first; sample++) {
            match := (len last + offset + direction*sample) % len last;
            point := cutlerp(first[sample], last[match], phase);
            nodes[used++] = Node(verb, int math->floor(point.x+0.5), int math->floor(point.y+0.5), 0, 0, 0, 0);
            verb = Segment;
        }
        if (closed) {
            nodes[used++] = Node(Close, 0, 0, 0, 0, 0, 0);
        }
        i = endleft;
        j = endright;
    }
    if (i != len left || j != len right || used == 0) {
        return nil;
    }
    return nodes[0:used];
}
