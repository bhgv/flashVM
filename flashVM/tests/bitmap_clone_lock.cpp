/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bitmap clones own writable pixels and immutable model bytes,
 * not the original's frozen paint picture. Exercise independent disposal.
 * RU: Клон владеет рабочими пикселями и моделью, но не замороженным
 * видимым снимком оригинала. Проверить независимое удаление.
 */
#define FVM_BITMAP_FIXTURE_ONLY
#include "standard_bitmap.cpp"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"clone lock:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
/* [GC:] EN: Lock, edit, clone, independently lock and dispose. No shared
 * native pointer may survive, and original paint pixels stay frozen.
 * RU: Заблокировать, изменить, клонировать, независимо заблокировать
 * и удалить. Нет общих нативных указателей; видимые пиксели заморожены. */
bool exercise(FVM_Context *context)
{
    FVM_Object *original = bitmap(context,3,2,true,0xff112233UL);
    FVM_BitmapState *source = fvm_bitmap_pixels(original);
    CHECK(source && fvm_bitmap_lock_picture(*original,true) == FVM_OK);
    FVM_BitmapState *frozen = fvm_bitmap_paint_source(original);
    CHECK(frozen && frozen != source && frozen->pixels[0] == 0x11);
    write(context,original,0,0,0xffaabbccUL);
    CHECK(source->pixels[0] == 0xaa && frozen->pixels[0] == 0x11);

    FvmPreviewVertex corner = {{1,2,0},{0,0,1},{255,0,0}};
    for (unsigned i = 0; i < 3; ++i)
    {
        source->preview_vertices.push_back(corner);
    }
    source->preview_corner_points.resize(3);
    source->preview_first_corners.resize(1);
    source->preview_projection.resize(1);
    source->preview_corner_points[0] = source->preview_corner_points[1] = source->preview_corner_points[2] = 0;
    source->preview_first_corners[0] = 0;
    source->preview_projection[0].values[0] = 123;
    source->preview_revision = 17;
    FVM_Value result = call(context,original,"clone");
    CHECK(result.type == FVM_VALUE_OBJECT && fvm_gc_pin(context,result.object) == FVM_OK);
    FVM_Object *clone = result.object;
    FVM_BitmapState *copy = fvm_bitmap_pixels(clone);
    CHECK(copy && copy != source && !copy->locked_picture && fvm_bitmap_paint_source(clone) == copy);
    CHECK(copy->pixels.begin() != source->pixels.begin() && copy->pixels[0] == 0xaa &&
        copy->preview_revision == 17 && copy->preview_vertices.size() == 3 &&
        copy->preview_vertices.begin() != source->preview_vertices.begin() &&
        copy->preview_vertices[0].position[0] == 1);
    CHECK(copy->preview_corner_points.size() == 3 && copy->preview_corner_points[2] == 0 &&
        copy->preview_corner_points.begin() != source->preview_corner_points.begin() &&
        copy->preview_first_corners.size() == 1 && copy->preview_first_corners[0] == 0 &&
        copy->preview_first_corners.begin() != source->preview_first_corners.begin() &&
        copy->preview_projection.size() == 1 && copy->preview_projection.begin() != source->preview_projection.begin());
    copy->preview_projection[0].values[0] = 456;
    CHECK(source->preview_projection[0].values[0] == 123);
    CHECK(fvm_bitmap_lock_picture(*clone,true) == FVM_OK &&
        fvm_bitmap_paint_source(clone) != frozen);
    write(context,clone,0,0,0xff556677UL);
    CHECK(copy->pixels[0] == 0x55 && fvm_bitmap_paint_source(clone)->pixels[0] == 0xaa &&
        source->pixels[0] == 0xaa && frozen->pixels[0] == 0x11);
    call(context,clone,"dispose");
    CHECK(copy->disposed && !copy->locked_picture && !copy->preview_revision &&
        !copy->preview_corner_points.capacity() && !copy->preview_first_corners.capacity() &&
        !copy->preview_projection.capacity() && source->preview_projection.size() == 1 &&
        fvm_bitmap_paint_source(original) == frozen && frozen->pixels[0] == 0x11);
    CHECK(fvm_bitmap_lock_picture(*original,false) == FVM_OK &&
        fvm_bitmap_paint_source(original) == source && source->pixels[0] == 0xaa);
    call(context,original,"dispose");
    CHECK(fvm_gc_unpin(context,clone) == FVM_OK && fvm_gc_unpin(context,original) == FVM_OK);
    CHECK(fvm_gc_collect(context,0) == FVM_OK);
    return true;
}
}


/* EN: Independent owner context. RU: Независимый контекст владельца. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config,&runtime) != FVM_OK ||
        fvm_context_create(runtime,&context) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool success = fvm_standard_install(context) == FVM_OK && exercise(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::printf("Bitmap clone lock: %s\n",success ? "PASS" : "FAIL");
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
