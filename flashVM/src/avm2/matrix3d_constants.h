/* Copyright (c) 2026 bhgv
 * EN: Define the sizes and native errors of the AVM2 Matrix3D contract.
 * RU: Задать размеры и нативные ошибки Matrix3D для AVM2.
 */
#ifndef FVM_AVM2_MATRIX3D_CONSTANTS_H
#define FVM_AVM2_MATRIX3D_CONSTANTS_H

#define FVM_MATRIX3D_ORDER 4U             /* Rows and columns of a homogeneous transform. */
#define FVM_MATRIX3D_ELEMENTS 16U         /* Number of column-major rawData entries. */
#define FVM_MATRIX3D_COMPONENTS 3U        /* Spatial coordinates in one packed input vertex. */
#define FVM_MATRIX3D_NULL_ARGUMENT 2007   /* A required geometry operand was null. */
#define FVM_MATRIX3D_ZERO_SCALE 2183      /* At least one requested scale factor was zero. */

#endif
