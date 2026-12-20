# Copyright (c) 2026 bhgv
# EN: Owner-local immutable segment reshaping.
# RU: Правка отдельных сегментов на неизменяемых копиях владельца.


# EN: Pull a segment without moving its endpoints. Promote straight and
# quadratic segments to cubics and keep the original gesture for Undo.
# RU: Потянуть сегмент, сохранив его концы. Отрезки и квадратичные кривые
# переводятся в кубические, а исходный контур остаётся в Undo.
editcurve(doc: ref Document, x, y: int): int
{
    e := doc.edit;
    if (x == e.origin.x && y == e.origin.y) {
        doc.shapes = e.base;
        return Ok;
    }
    shape := e.base[e.selected];
    at := e.handle/256;
    t := real (e.handle%256)/256.0;
    node := shape.nodes[at];
    previous := shape.nodes[at-1];
    close := node.verb == Close;
    if (close) {
        if (len shape.nodes == MaxNodes) {
            return Limit;
        }
        start := at-1;
        while (start > 0 && shape.nodes[start].verb != Move) {
            start--;
        }
        node = shape.nodes[start];
    }
    bx := real node.cx;
    by := real node.cy;
    cx := real node.c2x;
    cy := real node.c2y;
    if (node.verb == Quadratic) {
        cx = (2.0*bx + real node.x)/3.0;
        cy = (2.0*by + real node.y)/3.0;
        bx = (2.0*bx + real previous.x)/3.0;
        by = (2.0*by + real previous.y)/3.0;
    } else if (node.verb != Cubic) {
        bx = (2.0*real previous.x + real node.x)/3.0;
        by = (2.0*real previous.y + real node.y)/3.0;
        cx = (real previous.x + 2.0*real node.x)/3.0;
        cy = (real previous.y + 2.0*real node.y)/3.0;
    }
    weight := 3.0*t*(1.0-t);
    dx := real (x-e.origin.x)/weight;
    dy := real (y-e.origin.y)/weight;
    pulled := Node(Cubic, node.x, node.y, int (bx+dx), int (by+dy), int (cx+dx), int (cy+dy));
    if (!pointok(pulled.cx, pulled.cy) || !pointok(pulled.c2x, pulled.c2y)) {
        return Limit;
    }
    nodes := array[len shape.nodes + close] of Node;
    nodes[0:] = shape.nodes[:at];
    nodes[at] = pulled;
    nodes[at+1:] = shape.nodes[at+1-close:];
    joins := shape.joins;
    if (len joins != 0) {
        joins = array[len nodes] of {* => 0};
        joins[0:] = shape.joins[:at];
        joins[at+1:] = shape.joins[at+1-close:];
        # EN/RU: Independent handles at the changed edge / размыкание связанных ручек.
        joins[at-1] = 0;
    }
    result := array[len e.base] of ref Shape;
    result[0:] = e.base;
    result[e.selected] = ref Shape(shape.color, shape.width, shape.fill, nodes, nil, 0,
        joins, shape.objectid, shape.paint, nil);
    doc.shapes = result;
    return Ok;
}
