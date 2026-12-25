/* Copyright (c) 2026 bhgv
 * EN: Project and pick a tilted local plane using the C90 scene API; see README.md.
 * RU: Проекция и выбор наклонной локальной плоскости через API C90; см. README.ru.md.
 */
#include "flashvm/scene3d.h" /* EN: Numeric scene operations. / RU: Числовые операции сцены. */
#include <math.h> /* EN: Numeric checks. / RU: Числовые проверки. */
#include <stdio.h> /* EN: Diagnostics and output. / RU: Диагностика и вывод. */


/* EN: Demonstrate one nested transform and inverse pick.
 * RU: Показать вложенное преобразование и обратный выбор. */
int main(void)
{ /* EN: All objects are caller-owned stack values. / RU: Все объекты на стеке вызывающего. */
    FVM_Affine origin = {1, 0, 0, 1, 10, 20}; /* EN: Parent XY translation. / RU: Перенос родителя XY. */
    FVM_Affine identity = {1, 0, 0, 1, 0, 0}; /* EN: Local identity. / RU: Локальная единичная. */
    FVM_Scene3DMatrix parent, local, world, relative; /* EN: Caller-owned matrices. / RU: Матрицы вызывающего. */
    FVM_Scene3DCamera camera = {100, 50, 100}; /* EN: Center and focal pixels. / RU: Центр и фокус в пикселях. */
    double sx, sy, lx, ly; /* EN: Projected and recovered coordinates. / RU: Проекция и восстановленные координаты. */
    if (fvm_scene3d_from_affine(&origin, &parent) != FVM_OK || /* EN: Embed parent. / RU: Преобразовать родителя. */
        fvm_scene3d_from_affine(&identity, &local) != FVM_OK) /* EN: Embed local. / RU: Преобразовать локальную. */
    { /* EN: Report invalid input. / RU: Сообщить о неверном входе. */
        return 1; /* EN: No allocated owners to free. / RU: Выделенной памяти нет. */
    } /* EN: End check. / RU: Конец проверки. */
    parent.values[14] = 100; /* EN: Place parent 100 pixels in depth. / RU: Глубина родителя 100 пикселей. */
    local.values[0] = 0.6f; /* EN: Local X axis projects onto world X. / RU: Локальная X проецируется на мировую X. */
    local.values[2] = -0.8f; /* EN: Local X axis also changes Z. / RU: Локальная X меняет Z. */
    local.values[8] = 0.8f; /* EN: Local Z axis projects onto world X. / RU: Локальная Z проецируется на мировую X. */
    local.values[10] = 0.6f; /* EN: Local Z axis projects onto world Z. / RU: Локальная Z проецируется на мировую Z. */
    if (fvm_scene3d_compose(&parent, &local, &world) != FVM_OK || /* EN: Parent times local. / RU: Родитель на локальную. */
        fvm_scene3d_relative(&world, &parent, &relative) != FVM_OK || /* EN: Recover the parent-local transform. / RU: Восстановить локальную. */
        fabs(relative.values[2] - local.values[2]) > 1e-6) /* EN: Check one rotation coefficient. / RU: Проверить коэффициент вращения. */
    { /* EN: Reject failed composition. / RU: Обработать ошибку композиции. */
        return 1; /* EN: Ordinary error status. / RU: Обычный код ошибки. */
    } /* EN: End check. / RU: Конец проверки. */
    if (fvm_scene3d_project(&world, &camera, 25, 10, 0, &sx, &sy) != FVM_OK || /* EN: Project a point on z=0. / RU: Проецировать точку z=0. */
        fvm_scene3d_unproject(&world, &camera, sx, sy, &lx, &ly) != FVM_OK) /* EN: Cast ray back to plane. / RU: Обратный луч к плоскости. */
    { /* EN: Undefined ray or hidden point. / RU: Неопределённый луч или скрытая точка. */
        return 1; /* EN: Stop on checked failure. / RU: Завершить при проверенном отказе. */
    } /* EN: End check. / RU: Конец проверки. */
    printf("stage %.3f %.3f\nlocal %.3f %.3f\n", sx, sy, lx, ly); /* EN: Print Stage and local pixels. / RU: Пиксели сцены и локальные. */
    if (fabs(lx - 25) > 1e-6 || fabs(ly - 10) > 1e-6) /* EN: Check inverse consistency. / RU: Проверить обратное соответствие. */
    { /* EN: Report mismatch. / RU: Обработать несовпадение. */
        return 1; /* EN: A numerical test failed. / RU: Числовая проверка не прошла. */
    } /* EN: End check. / RU: Конец проверки. */
    return 0; /* EN: Success, no cleanup or VM context needed. / RU: Успех, очистка и контекст не нужны. */
} /* EN: End tutorial. / RU: Конец урока. */
