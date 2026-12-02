/* Copyright (c) 2026 bhgv
 * EN: Read edge geometry shared by shape and morph records.
 * RU: Чтение геометрии рёбер обычных и морфинг-фигур.
 */
#ifndef FVM_SWF_SHAPE_EDGES_HPP
#define FVM_SWF_SHAPE_EDGES_HPP /* Guard common twip edge decoding. */
#include "geometry.hpp"


/* EN: Keep exact twips until connected outlines are built.
 * RU: Сохранять точные координаты в твипах до сборки контуров. */
struct FVM_SWFEdge
{
    long x0, y0; /* Start point. */
    long cx, cy; /* Quadratic control point. */
    long x1, y1; /* End point. */
    bool curve;  /* Whether the edge has a quadratic control point. */
    bool begin;  /* Explicit stroke boundary caused by a move or style switch. */


    /* EN: Make an empty straight edge. / RU: Создать пустое прямое ребро. */
    FVM_SWFEdge() : x0(0), y0(0), cx(0), cy(0), x1(0), y1(0), curve(false), begin(false)
    {
    }
};


/* EN: Decode the straight or quadratic edge following an edge marker.
 * RU: Прочитать прямое или квадратичное ребро после маркера ребра. */
inline bool fvm_swf_read_edge(FVM_SWFReader &reader, long &x, long &y, FVM_SWFEdge &edge)
{
    edge.x0 = x;
    edge.y0 = y;
    const bool straight = reader.bits(1) != 0;
    const unsigned int count = (unsigned int)reader.bits(4) + 2;
    if (straight)
    {
        if (reader.bits(1))
        {
            x += reader.signed_bits(count);
            y += reader.signed_bits(count);
        }
        else if (reader.bits(1))
        {
            y += reader.signed_bits(count);
        }
        else
        {
            x += reader.signed_bits(count);
        }
    }
    else
    {
        edge.curve = true;
        edge.cx = x + reader.signed_bits(count);
        edge.cy = y + reader.signed_bits(count);
        x = edge.cx + reader.signed_bits(count);
        y = edge.cy + reader.signed_bits(count);
    }
    edge.x1 = x;
    edge.y1 = y;
    return reader.good() && fvm_swf_shape_coordinate(x) && fvm_swf_shape_coordinate(y) &&
        (!edge.curve || (fvm_swf_shape_coordinate(edge.cx) && fvm_swf_shape_coordinate(edge.cy)));
}


/* EN: Reverse a directed edge to use the other side of a fill boundary.
 * RU: Развернуть направленное ребро для другой стороны границы заливки. */
inline FVM_SWFEdge fvm_swf_reverse_edge(const FVM_SWFEdge &edge)
{
    FVM_SWFEdge out = edge;
    out.x0 = edge.x1;
    out.y0 = edge.y1;
    out.x1 = edge.x0;
    out.y1 = edge.y0;
    return out;
}
#endif
