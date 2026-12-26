/* Copyright (c) 2026 bhgv
 * [GC:] EN: Query spatial matrices on real native clips without changing 2D rendering.
 * RU: Запросить пространственные матрицы реальных клипов, не меняя вывод 2D.
 */
#include "flashvm/scene3d.h" /* EN: Shared spatial ABI. / RU: Общий пространственный ABI. */
#include "flashvm/movieclip.h" /* EN: Native MovieClip lifecycle and affine poses. / RU: Клипы и аффинные позы. */
#include "flashvm/standard.h" /* EN: Install native clip methods. / RU: Установка нативных методов. */
#include "flashvm/gc.h" /* [GC:] EN: Retain the root. / RU: Удержать корень. */
#include <math.h> /* EN: Compare numeric output. / RU: Сравнить числовой результат. */
#include <stdio.h> /* EN: Print results and diagnostics. / RU: Вывести результат и диагностику. */


/* [GC:] EN: Own a runtime and context, stage a parent pose, project a child point, then clear the pose.
 * RU: Создать runtime и контекст, сохранить позу родителя, спроецировать точку потомка, удалить позу. */
int main(void)
{ /* EN: All calls run on the owner thread. / RU: Все вызовы в потоке-владельце. */
    FVM_Config config; /* EN: Runtime defaults. / RU: Параметры runtime. */
    FVM_Runtime *runtime = 0; /* EN: Owned runtime handle. / RU: Владеющий дескриптор runtime. */
    FVM_Context *context = 0; /* EN: Own one context. / RU: Один собственный контекст. */
    FVM_Object *root = 0; /* [GC:] EN: Root clip pinned below. / RU: Корень закрепляется ниже. */
    FVM_Object *child = 0; /* [GC:] EN: Borrowed child retained by root. / RU: Потомок удерживается корнем. */
    FVM_Object *live = 0, *again = 0; /* [GC:] EN: Borrowed while root retains the matrix. / RU: Заимствованы, пока корень удерживает матрицу. */
    int pinned = 0; /* [GC:] EN: Track successful pin for error cleanup. / RU: Учёт корня для очистки. */
    int status = 1; /* EN: Fail until the whole example succeeds. / RU: Ошибка до полного успеха. */
    int has_pose; /* EN: Whether the actual parent chain has a spatial snapshot. / RU: Наличие позы среди предков. */
    FVM_Value args[2], result; /* EN: Method arguments and returned child. / RU: Аргументы и возвращённый потомок. */
    FVM_Affine root2d = {1, 0, 0, 1, 10, 20}; /* EN: Root translation in pixels. / RU: Перенос корня в пикселях. */
    FVM_Affine child2d = {1, 0, 0, 1, 5, 7}; /* EN: Child translation relative to root. / RU: Перенос потомка относительно корня. */
    FVM_Affine readback; /* EN: Caller-owned root affine snapshot. / RU: Копия affine корня вызывающего. */
    FVM_Scene3DMatrix pose, copied, world; /* EN: Independent caller-owned snapshots. / RU: Независимые копии вызывающего. */
    FVM_Scene3DCamera camera = {100, 50, 100}; /* EN: Center and focal distance in pixels. / RU: Центр и фокус в пикселях. */
    FVM_Scene3DCamera subtree_camera; /* EN: Drawing-root camera copy. / RU: Копия камеры корня рисования. */
    double x, y, z; /* EN: Independent Stage coordinate outputs. / RU: Разные выходные координаты сцены. */
    if (fvm_config_init(&config) != FVM_OK || /* EN: Select normal runtime defaults. / RU: Выбрать обычные настройки. */
        fvm_runtime_create(&config, &runtime) != FVM_OK || /* EN: Allocate runtime. / RU: Создать runtime. */
        fvm_context_create(runtime, &context) != FVM_OK || /* EN: Allocate a context. / RU: Создать контекст. */
        fvm_standard_install(context) != FVM_OK || /* EN: Enable native standard objects. / RU: Установить стандартные объекты. */
        fvm_movieclip_create(context, "root", 1, &root) != FVM_OK || /* EN: Create native parent. / RU: Создать родителя. */
        fvm_gc_pin(context, root) != FVM_OK) /* [GC:] EN: Keep parent and its graph alive. / RU: Удержать родителя и граф. */
    { /* EN: Any setup part may fail. / RU: Отказ возможен на любом шаге. */
        goto cleanup; /* EN: Destroy created owners only. / RU: Уничтожить только созданное. */
    } /* EN: End setup check. / RU: Конец проверки настройки. */
    pinned = 1; /* [GC:] EN: Release this root before context destruction. / RU: Снять корень перед уничтожением. */
    if (fvm_value_string(args, "child") != FVM_OK) /* EN: Child's native instance name. / RU: Имя нативного экземпляра потомка. */
    { /* EN: Stop on failed argument construction. / RU: Обработать ошибку аргумента. */
        goto cleanup; /* EN: Release runtime resources. / RU: Освободить ресурсы. */
    } /* EN: End argument check. / RU: Конец проверки аргумента. */
    fvm_value_number(args + 1, 1); /* EN: Place child at public depth one. / RU: Поместить потомка на глубину 1. */
    if (fvm_object_call(context, root, "createEmptyMovieClip", 2, args, &result) != FVM_OK || /* EN: Create real child edge. / RU: Создать реальную связь потомка. */
        result.type != FVM_VALUE_OBJECT) /* EN: Check returned handle type. / RU: Проверить тип возвращённого значения. */
    { /* EN: Reject failed method call. / RU: Обработать отказ метода. */
        goto cleanup; /* EN: Parent is still retained. / RU: Родитель ещё удерживается. */
    } /* EN: End child creation check. / RU: Конец проверки потомка. */
    child = result.object; /* [GC:] EN: Borrow until root is released. / RU: Заимствовать до снятия корня. */
    if (fvm_movieclip_set_matrix(context, root, &root2d) != FVM_OK || /* EN: Original 2D pose. / RU: Прежняя поза 2D. */
        fvm_movieclip_set_matrix(context, child, &child2d) != FVM_OK || /* EN: Child relative translation. / RU: Относительный перенос потомка. */
        fvm_scene3d_from_affine(&root2d, &pose) != FVM_OK) /* EN: Embed parent pose in space. / RU: Включить родителя в пространство. */
    { /* EN: Check both matrix assignments and conversion. / RU: Проверить обе записи и преобразование. */
        goto cleanup; /* EN: No device resources are allocated. / RU: Ресурсов устройства нет. */
    } /* EN: End matrix checks. / RU: Конец проверок матриц. */
    pose.values[14] = 100; /* EN: Move the parent away from the eye. / RU: Сдвинуть родителя от глаза. */
    if (fvm_scene3d_clip_set_pose(context, root, &pose) != FVM_OK || /* EN: Copy spatial pose into root. / RU: Скопировать позу в корень. */
        fvm_scene3d_clip_get_pose(context, root, &copied) != FVM_OK || /* EN: Obtain an independent authored copy. / RU: Получить независимую копию. */
        copied.values[14] != 100 || /* EN: Verify the stored depth. / RU: Проверить сохранённую глубину. */
        fvm_scene3d_clip_world_pose(context, child, &world, &has_pose) != FVM_OK || /* EN: Walk live native ancestry. / RU: Обойти реальных предков. */
        has_pose != 1 || /* EN: Spatial parent was found. / RU: Пространственный предок найден. */
        fvm_scene3d_project(&world, &camera, 25, 10, 0, &x, &y) != FVM_OK) /* EN: Project child's local point. / RU: Спроецировать локальную точку. */
    { /* EN: Reject invalid pose or projective geometry. / RU: Обработать неверную позу или проекцию. */
        goto cleanup; /* EN: Root cleanup releases the snapshot. / RU: Очистка корня освободит копию. */
    } /* EN: End spatial checks. / RU: Конец пространственных проверок. */
    printf("pose %d stage %.3f %.3f\n", has_pose, x, y); /* EN: Expected 1, 70, 43.5. / RU: Ожидается 1, 70, 43.5. */
    /* EN: Drawing excludes the spatial root pose; only the child translation remains.
     * RU: Рисование исключает пространственную позу корня; остаётся перенос потомка. */
    if (fvm_scene3d_clip_subtree_projection_state(context, child, root, 1, &copied,
            &subtree_camera) != FVM_NOT_FOUND ||
        fvm_scene3d_clip_subtree_projection_state(context, child, root, 0, &copied,
            &subtree_camera) != FVM_OK ||
        copied.values[12] != 5 || copied.values[13] != 7 || copied.values[14] != 0)
    {
        goto cleanup;
    }
    printf("subtree %.3f %.3f %.3f\n", copied.values[12], copied.values[13],
        copied.values[14]);
    if (fabs(x - 70) > 1e-6 || fabs(y - 43.5) > 1e-6 || /* EN: Verify the perspective result. / RU: Проверить перспективу. */
        fvm_scene3d_clip_set_pose(context, root, 0) != FVM_OK || /* EN: Remove the parent's spatial snapshot. / RU: Удалить пространственную копию родителя. */
        fvm_scene3d_clip_get_pose(context, root, &copied) != FVM_NOT_FOUND || /* EN: Explicit pose is absent. / RU: Явной позы нет. */
        fvm_scene3d_clip_world_pose(context, child, &world, &has_pose) != FVM_OK || /* EN: Recover the original native affine path. / RU: Получить прежнюю аффинную цепочку. */
        has_pose != 0 || fvm_scene3d_project(&world, &camera, 25, 10, 0, &x, &y) != FVM_OK) /* EN: Zero depth projection. / RU: Проекция с нулевой глубиной. */
    { /* EN: Validate the clear transition. / RU: Проверить переход после удаления. */
        goto cleanup; /* EN: Shared cleanup for every error. / RU: Общая очистка на любой ошибке. */
    } /* EN: End clear check. / RU: Конец проверки удаления. */
    printf("pose %d stage %.3f %.3f\n", has_pose, x, y); /* EN: Expected 0, 40, 37. / RU: Ожидается 0, 40, 37. */
    if (fabs(x - 40) > 1e-6 || fabs(y - 37) > 1e-6) /* EN: Confirm original 2D path before changing it. / RU: Проверить прежний путь 2D. */
    { /* EN: Reject a mismatching result. / RU: Отклонить неверный результат. */
        goto cleanup; /* EN: Release owners. / RU: Освободить владельцев. */
    } /* EN: End original path verification. / RU: Конец проверки прежнего пути. */
    pose.values[12] = 50; /* EN: Set a different X so synchronization is visible. / RU: Изменить X для проверки синхронизации. */
    if (fvm_scene3d_clip_set_transform(context, root, 0, &pose) != FVM_OK || /* EN: Atomically apply spatial and affine fallback. / RU: Атомарно применить позу и affine. */
        fvm_scene3d_clip_relative_pose(context, child, root, &copied, &has_pose) != FVM_OK || /* EN: Query child in root coordinates. / RU: Запросить потомка в координатах корня. */
        has_pose != 1 || copied.values[12] != 5 || copied.values[13] != 7 || copied.values[14] != 0 || /* EN: Check relative coordinates. / RU: Проверить относительные координаты. */
        fvm_movieclip_get_matrix(context, root, &readback) != FVM_OK) /* EN: Read the XY fallback from native display state. / RU: Прочитать XY из нативного состояния. */
    { /* EN: Report any failed transition or query. / RU: Обработать ошибку перехода или запроса. */
        goto cleanup; /* EN: Release managed graph. / RU: Освободить управляемый граф. */
    } /* EN: End combined transform check. / RU: Конец проверки объединённого перехода. */
    printf("relative %.3f %.3f %.3f\n", copied.values[12], copied.values[13], copied.values[14]); /* EN: Expect 5,7,0. / RU: Ожидается 5,7,0. */
    printf("fallback %.3f %.3f\n", readback.x0, readback.y0); /* EN: Expect 50,20, no perspective. / RU: Ожидается 50,20 без перспективы. */
    pose.values[12] = 80; /* EN: Change X using the live-object C API. / RU: Изменить X через C API живого объекта. */
    if (readback.x0 != 50 || readback.y0 != 20 ||
        fvm_scene3d_clip_get_matrix3d(context, root, &live) != FVM_OK ||
        fvm_scene3d_clip_get_matrix3d(context, root, &again) != FVM_OK || live != again ||
        fvm_scene3d_matrix3d_set(context, live, &pose) != FVM_OK ||
        fvm_movieclip_get_matrix(context, root, &readback) != FVM_OK ||
        readback.x0 != 80 || readback.y0 != 20)
    { /* EN: Reject loss of live identity or affine synchronization. / RU: Отклонить потерю идентичности или синхронизации affine. */
        goto cleanup;
    }
    printf("live %.3f %.3f\n", readback.x0, readback.y0); /* EN: Expect 80,20. / RU: Ожидается 80,20. */
    /* EN: Scalar writes preserve the live Matrix3D and its other components.
     * RU: Скалярная запись сохраняет живую Matrix3D и её остальные компоненты. */
    if (fvm_scene3d_clip_set_translation(context, root, FVM_SCENE3D_AXIS_Z, 125) != FVM_OK ||
        fvm_scene3d_clip_get_translation(context, root, FVM_SCENE3D_AXIS_Z, &z) != FVM_OK ||
        z != 125 || fvm_scene3d_clip_get_matrix3d(context, root, &again) != FVM_OK ||
        again != live)
    {
        goto cleanup;
    }
    printf("scalar %.3f\n", z);
    /* EN: Collapse and restore a signed scale through a spatial rotation.
     * RU: Свернуть и восстановить масштаб со знаком через пространственный поворот. */
    if (fvm_scene3d_clip_set_scale(context, root, FVM_SCENE3D_AXIS_X, -2) != FVM_OK ||
        fvm_scene3d_clip_set_scale(context, root, FVM_SCENE3D_AXIS_X, 0) != FVM_OK ||
        fvm_scene3d_clip_set_rotation(context, root, FVM_SCENE3D_AXIS_Y, 90) != FVM_OK ||
        fvm_scene3d_clip_set_scale(context, root, FVM_SCENE3D_AXIS_X, -2) != FVM_OK ||
        fvm_scene3d_clip_get_scale(context, root, FVM_SCENE3D_AXIS_X, &x) != FVM_OK ||
        fvm_scene3d_clip_get_rotation(context, root, FVM_SCENE3D_AXIS_Y, &y) != FVM_OK ||
        fvm_scene3d_clip_get_pose(context, root, &copied) != FVM_OK ||
        x != -2 || y != 90 || fabs(copied.values[2] - 2) > 1e-6 ||
        fvm_scene3d_clip_get_matrix3d(context, root, &again) != FVM_OK || again != live)
    {
        goto cleanup;
    }
    printf("basis %.3f %.3f %.3f\n", x, y, copied.values[2]);
    /* [GC:] EN: Do not keep borrowed references after detaching. / RU: Не сохранять заимствованные ссылки после отвязки. */
    live = again = 0;
    if (fvm_scene3d_clip_set_transform(context, root, &root2d, 0) != FVM_OK || /* EN: Restore 2D and clear pose in one operation. / RU: Восстановить 2D и удалить позу одной операцией. */
        fvm_scene3d_clip_get_pose(context, root, &copied) != FVM_NOT_FOUND || /* EN: Verify no explicit pose remains. / RU: Явной позы нет. */
        fvm_movieclip_get_matrix(context, root, &readback) != FVM_OK) /* EN: Read restored native affine. / RU: Прочитать восстановленную affine. */
    { /* EN: Reject incomplete restoration. / RU: Отклонить неполное восстановление. */
        goto cleanup; /* EN: Release owners. / RU: Освободить владельцев. */
    } /* EN: End return-to-2D check. / RU: Конец проверки возврата в 2D. */
    printf("reset %.3f %.3f\n", readback.x0, readback.y0); /* EN: Expect 10,20. / RU: Ожидается 10,20. */
    if (readback.x0 == 10 && readback.y0 == 20 &&
        fvm_scene3d_clip_get_translation(context, root, FVM_SCENE3D_AXIS_Z, &z) == FVM_OK && z == 0) /* EN: Verify unchanged 2D coordinates. / RU: Проверить исходные координаты 2D. */
    { /* EN: All numeric results passed. / RU: Все числовые проверки прошли. */
        status = 0; /* EN: Success. / RU: Успех. */
    } /* EN: End result check. / RU: Конец проверки результата. */
cleanup: /* EN: Reverse-order release on both success and failure. / RU: Очистка в обратном порядке. */
    if (pinned) /* [GC:] EN: Balance the one successful pin. / RU: Снять одно успешное закрепление. */
    { /* EN: Root and child may be reclaimed after this. / RU: Корень и потомок могут быть собраны далее. */
        if (fvm_gc_unpin(context, root) != FVM_OK) /* EN: Check root accounting. / RU: Проверить учёт корней. */
        { /* EN: An unexpected cleanup error is a failure. / RU: Ошибка очистки означает отказ. */
            status = 1; /* EN: Preserve failure result. / RU: Сохранить результат отказа. */
        } /* EN: End unpin result check. / RU: Конец проверки снятия корня. */
    } /* EN: End pin guard. / RU: Конец проверки закрепления. */
    if (context) /* EN: Destroy only an initialized context. / RU: Уничтожить только созданный контекст. */
    { /* EN: Context releases managed graph storage. / RU: Контекст освобождает граф управляемых объектов. */
        fvm_context_destroy(context); /* EN: Release clips and snapshots. / RU: Освободить клипы и копии. */
    } /* EN: End context cleanup. / RU: Конец очистки контекста. */
    if (runtime) /* EN: Runtime outlives context. / RU: Runtime живёт дольше контекста. */
    { /* EN: Release the final owning handle. / RU: Освободить последний дескриптор владельца. */
        fvm_runtime_destroy(runtime); /* EN: No VM objects remain. / RU: Объектов VM больше нет. */
    } /* EN: End runtime cleanup. / RU: Конец очистки runtime. */
    return status; /* EN: Nonzero on any failed check. / RU: Ненулевой код при отказе. */
} /* EN: End tutorial. / RU: Конец урока. */
