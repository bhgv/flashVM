/* Copyright (c) 2026 bhgv
 * EN: Configure logical native video planes before supplying media.
 * RU: Настроить логические видеоплоскости до подачи медиа.
 */
#include "flashvm/stage_video.h" /* Owner-thread API / API владельца. */
#include "flashvm/avm1_camera.h" /* Host camera grant / Разрешение камеры. */
#include "flashvm/standard.h"  /* Native Camera class / Класс Camera. */
#include "flashvm/property.h"  /* Camera.get / Получение объекта. */
#include "flashvm/stage.h"       /* Redraw coalescing / Запрос перерисовки. */
#include <stdio.h>              /* Report results / Вывести результат. */
#include <string.h>             /* Initialize frame / Инициализировать кадр. */
#include <stdlib.h>             /* Exit statuses / Коды завершения. */

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "stage video line %d: %s\n", __LINE__, #condition); \
    result = EXIT_FAILURE; goto cleanup; } } while (0) /* Keep cleanup on errors / Очистка при отказе. */


/* EN: Demonstrate host ownership, placement and no-frame result; no file or window.
 * RU: Показать владение хоста, размещение и отсутствие кадра, без файла и окна. */
int main(void)
{
    FVM_Config config;                       /* Runtime parameters / Параметры VM. */
    FVM_Runtime *runtime = 0;                /* Owned until runtime_destroy / Владение. */
    FVM_Context *context = 0;                /* Owner-local VM / VM владельца. */
    FVM_StageVideoPlacement position = {10, 20, 320, 180, 0}; /* Logical stage pixels / Пиксели. */
    FVM_StageVideoSampling sampling = {-0.5, 0.5, 2, 3}; /* Crop / Область источника. */
    FVM_StageVideoSampling actual;           /* Independent crop copy / Копия области. */
    FVM_StageVideoInfo info;                  /* Copied descriptor / Копия описателя. */
    unsigned int count;                      /* Host plane capacity / Число плоскостей. */
    int requested;                           /* Coalesced redraw flag / Флаг обновления. */
    int configured;                          /* Rotation policy / Настройка поворота. */
    int effective;                           /* Displayed degrees / Угол показа. */
    FVM_Value camera_class, camera;          /* Borrowed registered Camera / Зарегистрированная камера. */
    FVM_MediaFrame frame;                     /* Borrowed synthetic image / Синтетический кадр. */
    unsigned char captured[4] = {255, 0, 0, 255}; /* One pixel / Один пиксель. */
    unsigned char copied[4];                  /* Host snapshot / Снимок хоста. */
    int result = EXIT_SUCCESS;               /* Return success only if all checks pass / Итог. */
    unsigned char rgba[4] = {23, 45, 67, 255}; /* Host background / Фон хоста. */
    FVM_RasterSurface raster;                 /* Host-owned pixel view / Растр хоста. */
    const FVM_Affine view = {1, 0, 0, 1, 0, 0}; /* Logical to raster / Матрица. */
    unsigned char untouched = 17;            /* Sentinel, preserved if frame is missing / Контроль. */

    CHECK(fvm_config_init(&config) == FVM_OK);                           /* Start defaults / Defaults. */
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);               /* Allocate runtime / Runtime. */
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);               /* Allocate VM / Контекст. */
    CHECK(fvm_stage_video_count(context, &count) == FVM_OK && !count);    /* No implicit hardware / Нет HW. */
    CHECK(fvm_stage_video_configure(context, 2) == FVM_OK);               /* Host opts in / Подключить. */
    CHECK(fvm_stage_video_set_rotation(context, 0, 90) == FVM_OK);       /* Turn clockwise / Поворот. */
    CHECK(fvm_stage_video_get_rotation(context, 0, &configured, &effective) == FVM_OK);
    CHECK(configured == 90 && effective == 90);                          /* Verify / Проверить. */
    CHECK(fvm_stage_video_set_rotation(context, 0, FVM_STAGE_VIDEO_ROTATION_AUTO) == FVM_OK);
    CHECK(fvm_stage_video_attach_camera(context, 0, 0) == FVM_OK);    /* No implicit camera / Без камеры. */
    CHECK(fvm_stage_video_place(context, 0, &position) == FVM_OK);         /* Set viewport / Позиция. */
    CHECK(fvm_stage_video_set_sampling(context, 0, &sampling) == FVM_OK); /* Crop / Выборка. */
    CHECK(fvm_stage_video_get_sampling(context, 0, &actual) == FVM_OK);  /* Copy / Копия. */
    CHECK(actual.pan_x == -0.5 && actual.pan_y == 0.5 && actual.zoom_x == 2 && actual.zoom_y == 3); /* Readback / Проверка. */
    CHECK(fvm_stage_take_update(context, &requested) == FVM_OK && requested); /* Consume redraw / Забрать. */
    info.struct_size = sizeof(info);                                     /* ABI check / Размер ABI. */
    CHECK(fvm_stage_video_info(context, 0, &info) == FVM_OK);              /* Snapshot / Описатель. */
    CHECK(!info.attached && !info.frame_bytes && info.frame_status == FVM_NOT_FOUND); /* Empty / Пусто. */
    CHECK(info.placement.x == 10 && info.placement.height == 180);        /* Geometry stored / Сохранено. */
    CHECK(fvm_stage_video_copy(context, 0, info.revision, &untouched, 1) == FVM_NOT_FOUND); /* No frame. */
    raster.pixels = rgba;                                                /* Borrow array / Заимствовать. */
    raster.width = 1;                                                    /* One column / Столбец. */
    raster.height = 1;                                                   /* One row / Строка. */
    raster.stride = 4;                                                   /* Bytes per row / Байт в строке. */
    CHECK(fvm_stage_video_composite(context, &raster, &view) == FVM_OK); /* No frame is a no-op / Без кадра. */
    CHECK(rgba[0] == 23 && rgba[1] == 45 && rgba[2] == 67 && rgba[3] == 255); /* Background retained / Фон. */
    CHECK(untouched == 17);                                              /* No writes on failure / Нет записи. */
    CHECK(fvm_standard_install(context) == FVM_OK); /* Install native services / Сервисы. */
    CHECK(fvm_avm1_set_camera_source(context, "Synthetic preview") == FVM_OK); /* Grant / Разрешение. */
    CHECK(fvm_get_global(context, "Camera", &camera_class) == FVM_OK && camera_class.type == FVM_VALUE_OBJECT);
    CHECK(fvm_object_call(context, camera_class.object, "get", 0, 0, &camera) == FVM_OK && camera.type == FVM_VALUE_OBJECT);
    CHECK(fvm_stage_video_attach_camera(context, 0, camera.object) == FVM_OK);
    memset(&frame, 0, sizeof(frame)); /* Initialize only video fields / Инициализация видео. */
    frame.kind = FVM_MEDIA_VIDEO;
    frame.data = captured;
    frame.size = frame.stride = sizeof(captured);
    frame.width = frame.height = 1;
    CHECK(fvm_avm1_camera_frame(context, &frame) == FVM_OK);
    CHECK(fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached && info.frame_bytes == 4);
    CHECK(fvm_stage_video_copy(context, 0, info.revision, copied, sizeof(copied)) == FVM_OK);
    CHECK(memcmp(captured, copied, sizeof(copied)) == 0);
    CHECK(fvm_avm1_camera_frame(context, 0) == FVM_OK);
    CHECK(fvm_stage_video_info(context, 0, &info) == FVM_OK && info.attached && info.frame_status == FVM_NOT_FOUND);
    CHECK(fvm_avm1_set_camera_source(context, 0) == FVM_OK);
    CHECK(fvm_stage_video_info(context, 0, &info) == FVM_OK && !info.attached);
    CHECK(fvm_stage_video_configure(context, 0) == FVM_OK);               /* Retire all planes / Удалить. */
    CHECK(fvm_stage_video_count(context, &count) == FVM_OK && !count);    /* Confirm retirement / Проверка. */
    puts("PASS C90 native video plane placement, sampling, camera and empty snapshot");    /* Observable success / Итог. */
cleanup:                                                                /* Common cleanup / Очистка. */
    if (context)                                                        /* Release only created VM / Если создана. */
    {
        fvm_context_destroy(context);                                   /* Release plane roots/copies / Корни. */
    }
    if (runtime)                                                        /* Release only created runtime / Если создан. */
    {
        fvm_runtime_destroy(runtime);                                   /* Final native cleanup / Освободить. */
    }
    return result;                                                      /* Exit status / Код завершения. */
}                                                                       /* End example / Конец. */
