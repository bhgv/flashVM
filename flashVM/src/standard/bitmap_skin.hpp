/* Copyright (c) 2027 bhgv
 * [GC:] EN: Private SMD bind data. No script references or borrowed buffers.
 * RU: Закрытые исходные данные SMD без ссылок на скрипт и заимствованных буферов.
 */
#ifndef FVM_BITMAP_SKIN_HPP
#define FVM_BITMAP_SKIN_HPP
#include "geometry_support.hpp"
#include "bitmap_skin_constants.h"
#include <stdint.h>


struct FvmSkinPoint
{
    double rest[3]; /* Bind position / Исходные координаты. */
    double links[FVM_SKIN_LINK_FIELDS]; /* Bone IDs and weights / Номера костей и веса. */
    unsigned long length; /* Used link fields / Заполненные поля. */
};


struct FvmSkinFace
{
    size_t indices[3]; /* Original input point indices / Индексы входных точек. */
    unsigned long rgb; /* Flat RGB24 material / Цвет грани. */
};


struct SkinTransform
{
    double v[FVM_SKIN_FIELDS]; /* Rotation, bind and posed pivots / Поворот и два центра. */
};


struct FvmSkinBox
{
    double low[3];  /* Lower corner / Минимум. */
    double high[3]; /* Upper corner / Максимум. */
};


struct FvmSkinBatch
{
    FvmSkinBox box; /* Rest bounds / Исходные границы. */
    uint64_t mask;  /* Influencing joints / Список влияющих костей. */
};


struct FvmBitmapSkin
{
    fvm_detail::vector<FvmSkinPoint> points; /* Checked source points / Проверенные вершины. */
    fvm_detail::vector<FvmSkinFace> faces; /* Checked topology / Проверенная сетка. */
    fvm_detail::vector<FvmSkinBatch> batches; /* Immutable rest bounds / Исходные группы. */
    fvm_detail::vector<SkinTransform> palette; /* Pending GPU transforms / Матрицы для GPU. */
    fvm_detail::vector<FvmSkinBox> boxes; /* Conservative posed bounds / Границы позы. */
    uint64_t revision; /* Immutable VBO identity / Номер неизменной сетки. */
    size_t bones; /* Required palette size / Размер палитры. */


    /* EN: New and static bitmaps have no pose target.
     * RU: У новых и статических изображений нет скелета. */
    FvmBitmapSkin() : revision(0), bones(0) {}


    /* EN: Transfer a complete validated snapshot without allocation.
     * RU: Перенести проверенный снимок целиком без выделения памяти. */
    void swap(FvmBitmapSkin &other)
    {
        points.swap(other.points);
        faces.swap(other.faces);
        batches.swap(other.batches);
        palette.swap(other.palette);
        boxes.swap(other.boxes);
        const uint64_t ticket = revision;
        revision = other.revision;
        other.revision = ticket;
        const size_t saved = bones;
        bones = other.bones;
        other.bones = saved;
    }


    /* EN: Free all source arrays on model replacement or disposal.
     * RU: Освободить исходные массивы при смене модели или удалении. */
    void reset()
    {
        FvmBitmapSkin empty;
        swap(empty);
    }
};
#endif
