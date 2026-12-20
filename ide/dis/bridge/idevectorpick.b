# Copyright (c) 2026 bhgv
# EN: Query immutable contours for object and contour selection.
# RU: Проверять неизменяемые контуры для выделения объектов и границ.


# EN: Query an immutable path for contour distance, containment and the
# closest segment parameter in units of 1/256. Prune distant curve hulls.
# RU: Для неизменяемого контура найти расстояние, попадание в заливку
# и параметр ближайшего сегмента в долях 1/256. Пропускать удалённые кривые.
editprobe(e: ref Edit, shape: ref Shape, x, y: int, radius: real): (real,int,int,int)
{
    best := radius*radius+1.0;
    if (shape.author == BrushCurves) {
        return (best, 0, -1, 0);
    }
    edge := -1;
    t := 0;
    (left,top,right,bottom) := pickbounds(e,shape);
    if (real x < real left-radius || real x > real right+radius || real y < real top-radius || real y > real bottom+radius) {
        return (best,0,edge,t);
    }
    previous := Point(0,0);
    start := previous;
    winding := 0;
    for (i := 0; i < len shape.nodes; i++) {
        n := shape.nodes[i];
        if (n.verb == Move) {
            previous = start = Point(n.x,n.y);
            continue;
        }
        end := Point(n.x,n.y);
        if (n.verb == Close) {
            end = start;
        }
        low := previous.y;
        high := end.y;
        if (low > high) {
            (low,high) = (high,low);
        }
        minx := previous.x;
        maxx := end.x;
        if (minx > maxx) {
            (minx,maxx) = (maxx,minx);
        }
        for (control := 0; control < 2; control++) {
            if (n.verb != Cubic && (control != 0 || n.verb != Quadratic)) {
                continue;
            }
            cx := n.cx;
            cy := n.cy;
            if (control) {
                cx = n.c2x;
                cy = n.c2y;
            }
            if (cy < low) {
                low = cy;
            }
            if (cy > high) {
                high = cy;
            }
            if (cx < minx) {
                minx = cx;
            }
            if (cx > maxx) {
                maxx = cx;
            }
        }
        if (real y < real low-radius || real y > real high+radius || real x > real maxx+radius ||
            ((!shape.fill || y < low || y > high) && real x < real minx-radius)) {
            previous = end;
            continue;
        }
        begin := previous;
        steps := 1;
        if (n.verb == Quadratic || n.verb == Cubic) {
            steps = 64;
            if (maxx-minx < 24 && high-low < 24) {
                steps = 8;
            }
        }
        for (step := 1; step <= steps; step++) {
            next := end;
            if (steps > 1) {
                next = curvepoint(begin,n,step,steps);
            }
            dx := real (next.x-previous.x);
            dy := real (next.y-previous.y);
            length := dx*dx+dy*dy;
            along := 0.0;
            if (length > 0.0) {
                along = (real (x-previous.x)*dx+real (y-previous.y)*dy)/length;
                if (along < 0.0) {
                    along = 0.0;
                }
                if (along > 1.0) {
                    along = 1.0;
                }
            }
            ex := real (x-previous.x)-dx*along;
            ey := real (y-previous.y)-dy*along;
            distance := ex*ex+ey*ey;
            if (distance < best) {
                best = distance;
                edge = i;
                t = int (256.0*(real (step-1)+along)/real steps+0.5);
            }
            if ((previous.y > y) != (next.y > y)) {
                if (x < previous.x+(y-previous.y)*(next.x-previous.x)/(next.y-previous.y)) {
                    if (next.y > previous.y) {
                        winding++;
                    } else {
                        winding--;
                    }
                }
            }
            previous = next;
        }
    }
    return (best,shape.fill && winding != 0,edge,t);
}


# EN: Return only contour distance and fill containment to ordinary pickers.
# RU: Возвращать обычным инструментам расстояние до контура и попадание в заливку.
editquery(e: ref Edit, shape: ref Shape, x, y: int, radius: real): (real,int)
{
    (distance, inside, unusededge, unusedposition) := editprobe(e, shape, x, y, radius);
    return (distance, inside);
}


# Select topmost filled containment first for Objects; otherwise globally nearest
# eligible contour, preserving topmost ties. Nodes retains an existing selected
# figure on a distant click so marquee editing does not choose an unrelated fill.
editpick(doc: ref Document, x, y: int): int
{
    found := -1;
    best := real doc.pickradius*real doc.pickradius+1.0;
    for (i := len doc.shapes-1; i >= 0; i--) {
        shape := doc.shapes[i];
        if (doc.tool == Select && shape.fill && len shape.area == GridBytes && covered(shape.area,x,y)) {
            return i;
        }
        (distance,inside) := editquery(doc.edit,doc.shapes[i],x,y,doc.pickradius);
        if (doc.tool == Select && inside) {
            return i;
        }
        if (distance <= real doc.pickradius*real doc.pickradius && distance < best) {
            best = distance;
            found = i;
        }
    }
    if (doc.tool == Nodes && found < 0) {
        return doc.edit.selected;
    }
    return found;
}


# Return conservative bounds including quadratic controls for one borrowed shape.
editbounds(shape: ref Shape): (int, int, int, int)
{
    left := 5000;
    top := 3000;
    right := -4000;
    bottom := -2400;
    for (i := 0; i < len shape.nodes; i++) {
        n := shape.nodes[i];
        if (n.verb == Close) {
            continue;
        }
        if (n.x < left) {
            left = n.x;
        }
        if (n.y < top) {
            top = n.y;
        }
        if (n.x > right) {
            right = n.x;
        }
        if (n.y > bottom) {
            bottom = n.y;
        }
        for (control := 0; control < 2; control++) {
            if (n.verb != Cubic && (control != 0 || n.verb != Quadratic)) {
                continue;
            }
            cx := n.cx;
            cy := n.cy;
            if (control) {
                cx = n.c2x;
                cy = n.c2y;
            }
            if (cx < left) {
                left = cx;
            }
            if (cy < top) {
                top = cy;
            }
            if (cx > right) {
                right = cx;
            }
            if (cy > bottom) {
                bottom = cy;
            }
        }
    }
    return (left, top, right, bottom);
}


# Squared distance admission uses bounded logical coordinates; returns a hit.
editnear(x, y, a, b, radius: int): int
{
    return (x-a)*(x-a)+(y-b)*(y-b) <= radius*radius;
}


# Reuse conservative bounds for the exact immutable selected/picked shape.
# The owner retains one shape reference only; a new geometry identity invalidates
# automatically, independently of revisions, Undo and worker publication.
pickbounds(e: ref Edit, shape: ref Shape): (int,int,int,int)
{
    if (e == nil) {
        return editbounds(shape);
    }
    if (e.boundshape != shape || len e.boundbox != 4) {
        (l,t,r,b) := editbounds(shape);
        e.boundbox = array[] of {l,t,r,b};
        e.boundshape = shape;
    }
    box := e.boundbox;
    return (box[0],box[1],box[2],box[3]);
}
