/* Copyright (c) 2027 bhgv
 * EN: Checked array layout shared with the SMD reader and preview renderer.
 * RU: Проверенная раскладка массивов чтения и отображения SMD.
 */
#ifndef FVM_BITMAP_SKIN_CONSTANTS_H
#define FVM_BITMAP_SKIN_CONSTANTS_H
#define FVM_SKIN_BONES 64U       /* SMD joint limit / Предел суставов SMD. */
#define FVM_SKIN_LINK_FIELDS 10U /* Four pairs and a residual / Четыре пары и остаток. */
#define FVM_SKIN_FIELDS 15U      /* Rotation, bind and posed pivots / Поворот и два центра. */
#define FVM_SKIN_MAX_SUM 1.00001 /* SMD rounding tolerance / Допуск округления весов SMD. */
#define FVM_SKIN_INPUTS 4U       /* Points, faces, links, palette / Точки, грани, веса, матрицы. */
#define FVM_SKIN_UPDATE 1U       /* Only the palette / Только матрицы. */
#define FVM_RIG_INPUTS 3U          /* Joint table, frame, goal / Суставы, кадр, цель. */
#define FVM_RIG_GOAL 5U            /* Joint, chain length, XYZ / Сустав, длина цепочки, XYZ. */
#define FVM_RIG_REACH 100.0        /* Drag sphere / Радиус перемещения цели. */
#define FVM_RIG_COMPONENT 1e6      /* Local coordinate limit / Предел координаты. */
#define FVM_RIG_ROTATION 1.00001   /* Unit direction with tolerance / Допуск направления. */
#define FVM_RIG_MATRIX 9U          /* Rotation elements / Элементы поворота. */
#define FVM_RIG_CHANGES 4U         /* Two joint/rotation pairs / Две пары сустав-поворот. */
#define FVM_RIG_JOINT_WORK 64U     /* Reads and up to three FK passes / Чтение и до трёх обходов. */
#define FVM_SKIN_BATCH 8U          /* Faces per admission box / Граней в группе допуска. */
#define FVM_SKIN_BOX_PAD 0.001     /* Weight and float error / Допуск веса и округления. */
#define FVM_SKIN_GL_LIMIT 4.0      /* Maximum affine input for GLES / Предел данных GLES. */
#define FVM_SKIN_GL_ROWS 3U        /* Affine rows per bone / Строки на кость. */
#endif
