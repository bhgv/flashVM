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
#endif
