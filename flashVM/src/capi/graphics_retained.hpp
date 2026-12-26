/* Copyright (c) 2026 bhgv
 * [GC:] EN: Internal retained geometry shared by single-pen and batch drawing.
 * RU: Сохраняемая геометрия, общая для пера и пакетного рисования.
 */
#ifndef FVM_GRAPHICS_RETAINED_HPP
#define FVM_GRAPHICS_RETAINED_HPP
#include "flashvm/graphics_path.h"
#include "flashvm/graphics_mesh.h"

namespace fvm_graphics_retained
{


/* [GC:] EN: Borrow validated native drawing state and path table of clip.
 * Context owns both output edges. No script runs; failure does not publish.
 * RU: Заимствовать проверенное состояние рисования и таблицу путей clip.
 * Обе ссылки принадлежат context. Скрипт не выполняется; отказ не публикует. */
FVM_Result retained(FVM_Context *context, FVM_Object *clip, FVM_Object *&data, FVM_Object *&paths);


/* [GC:] EN: Copy path and optional mesh into a new part. Winding selects
 * fill rule. Context owns clip, or the caller provides both staged private
 * state and staged path table. Numeric inputs are borrowed during the call.
 * Failure leaves the previous geometry unchanged; no script or device access.
 * RU: Копировать path и необязательный mesh в новую часть. winding — правило
 * заливки. clip принадлежит context либо переданы временные состояние и
 * таблица путей. Численный ввод заимствован до возврата. Ошибка сохраняет
 * прежнюю геометрию; без скрипта и устройств. */
FVM_Result append_path(FVM_Context *context, FVM_Object *clip, const FVM_Path *path,
    unsigned int winding, const FVM_GraphicsMesh *mesh,
    FVM_Object *staged_data = 0, FVM_Object *staged_paths = 0);


/* EN: Own one temporary mesh from the numerical C ABI.
 * RU: Владеть одним временным mesh численного C ABI. */
struct OwnedMesh
{
    FVM_GraphicsMesh *value; /* EN: Managed by the C ABI. / RU: Владение C ABI. */


    /* EN: Start empty. / RU: Начать с пустого указателя. */
    OwnedMesh() : value(0)
    {
    }


    /* EN: Release temporary geometry. / RU: Освободить временную геометрию. */
    ~OwnedMesh()
    {
        fvm_graphics_mesh_destroy(value);
    }

private:
    OwnedMesh(const OwnedMesh &); /* EN/RU: Noncopyable. / Без копирования. */
    OwnedMesh &operator=(const OwnedMesh &); /* EN/RU: Noncopyable. / Без копирования. */
};


/* EN: Own one temporary path from the numerical C ABI.
 * RU: Владеть одним временным путём численного C ABI. */
struct OwnedPath
{
    FVM_Path *value; /* EN: Managed by the C ABI. / RU: Владение C ABI. */


    /* EN: Start empty. / RU: Начать с пустого указателя. */
    OwnedPath() : value(0)
    {
    }


    /* EN: Release temporary geometry. / RU: Освободить временную геометрию. */
    ~OwnedPath()
    {
        fvm_path_destroy(value);
    }

private:
    OwnedPath(const OwnedPath &); /* EN/RU: Noncopyable. / Без копирования. */
    OwnedPath &operator=(const OwnedPath &); /* EN/RU: Noncopyable. / Без копирования. */
};
}
#endif
