/* Copyright (c) 2027 bhgv
 * [GC:] EN: Private SMD bind data. No script references or borrowed buffers.
 * RU: Закрытые исходные данные SMD без ссылок на скрипт и заимствованных буферов.
 */
#ifndef FVM_BITMAP_SKIN_HPP
#define FVM_BITMAP_SKIN_HPP
#include "geometry_support.hpp"
#include "bitmap_skin_constants.h"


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


struct FvmBitmapSkin
{
    fvm_detail::vector<FvmSkinPoint> points; /* Checked source points / Проверенные вершины. */
    fvm_detail::vector<FvmSkinFace> faces; /* Checked topology / Проверенная сетка. */
    size_t bones; /* Required palette size / Размер палитры. */


    /* EN: New and static bitmaps have no pose target.
     * RU: У новых и статических изображений нет скелета. */
    FvmBitmapSkin() : bones(0) {}


    /* EN: Transfer a complete validated snapshot without allocation.
     * RU: Перенести проверенный снимок целиком без выделения памяти. */
    void swap(FvmBitmapSkin &other)
    {
        points.swap(other.points);
        faces.swap(other.faces);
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
