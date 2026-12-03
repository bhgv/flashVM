# Copyright (c) 2026 bhgv
# EN: Lower SVG endpoint arcs to editable cubic Bézier spans.
# RU: Переводить дуги SVG, заданные концами, в редактируемые кубики Безье.


# EN: Rotate and translate a point on the source ellipse.
# RU: Повернуть и перенести точку исходного эллипса.
svgarcpoint(x, y, cosine, sine: real, center: SvgPoint): SvgPoint
{
    return SvgPoint(center.x+x*cosine-y*sine, center.y+x*sine+y*cosine);
}


# EN: Resolve an endpoint arc's ellipse and sweep. Emit cubic spans of at
# most a quarter turn, applying the import matrix only when storing a node.
# The two arc flags and the radii come from the already tokenized command.
# RU: Найти эллипс и направление обхода по концам дуги. Записать кубики не
# длиннее четверти оборота, применяя матрицу только при записи узла.
svgarc(path: ref SvgPath, start, end, radii: SvgPoint, rotation: real,
       large, sweep: int, math: Math, r: ref Reader)
{
    if (radii.x < 0.0 || radii.y < 0.0) {
        r.bad = 1;
        return;
    }
    if (start.x == end.x && start.y == end.y) {
        return;
    }
    if (radii.x == 0.0 || radii.y == 0.0) {
        svgappend(path, Segment, end, start, start, r);
        return;
    }
    radians := rotation*0.017453292519943295;
    cosine := math->cos(radians);
    sine := math->sin(radians);
    hx := (start.x-end.x)*0.5;
    hy := (start.y-end.y)*0.5;
    xp := hx*cosine+hy*sine;
    yp := hy*cosine-hx*sine;
    ux := xp/radii.x;
    uy := yp/radii.y;
    square := ux*ux+uy*uy;
    if (square > 1.0) {
        scale := math->sqrt(square);
        radii.x *= scale;
        radii.y *= scale;
        ux /= scale;
        uy /= scale;
        square = 1.0;
    }
    if (!(square > 0.0)) {
        r.bad = 1;
        return;
    }
    factor := math->sqrt((1.0-square)/square);
    if (large == sweep) {
        factor = -factor;
    }
    cx := uy*factor;
    cy := -ux*factor;
    center := svgarcpoint(cx*radii.x, cy*radii.y, cosine, sine,
        SvgPoint((start.x+end.x)*0.5, (start.y+end.y)*0.5));
    angle := math->atan2(uy-cy, ux-cx);
    finish := math->atan2(-uy-cy, -ux-cx);
    delta := finish-angle;
    if (sweep && delta < 0.0) {
        delta += 6.283185307179586;
    } else if (!sweep && delta > 0.0) {
        delta -= 6.283185307179586;
    }
    pieces := 1;
    while (delta > real pieces*1.5707963267948966 || delta < -real pieces*1.5707963267948966) {
        pieces++;
    }
    step := delta/real pieces;
    tangent := (4.0/3.0)*math->sin(step*0.25)/math->cos(step*0.25);
    for (i := 0; i < pieces && !r.bad; i++) {
        a := angle+step*real i;
        b := a+step;
        ax := math->cos(a);
        ay := math->sin(a);
        bx := math->cos(b);
        by := math->sin(b);
        first := svgarcpoint(radii.x*(ax-tangent*ay), radii.y*(ay+tangent*ax), cosine, sine, center);
        last := svgarcpoint(radii.x*(bx+tangent*by), radii.y*(by-tangent*bx), cosine, sine, center);
        next := end;
        if (i+1 < pieces) {
            next = svgarcpoint(radii.x*bx, radii.y*by, cosine, sine, center);
        }
        svgappend(path, Cubic, next, first, last, r);
    }
}
