/* Copyright (c) 2026 bhgv
 * EN: Shared ATF framing identifiers for native parsing and guest admission.
 * RU: Общие идентификаторы ATF для нативного разбора и допуска гостя.
 */
#ifndef FLASHVM_GRAPHICS_ATF_WIRE_H
#define FLASHVM_GRAPHICS_ATF_WIRE_H

#define FVM_ATF_MARKER_OFFSET 6U /* Version marker relative to signature / Маркер относительно сигнатуры. */
#define FVM_ATF_VERSION_OFFSET 7U /* Version after extended marker / Версия после маркера. */
#define FVM_ATF_VERSION_2 2U /* BE32 lengths, three platforms / Длины BE32, три платформы. */
#define FVM_ATF_VERSION_3 3U /* Adds ETC2/EAC / Добавляет ETC2/EAC. */

#endif
