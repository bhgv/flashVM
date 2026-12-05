/* Copyright (c) 2026 bhgv
 * EN: Write value regions and exact relocations for the continuation graph.
 * RU: Записать значения и точные правки адресов для графа продолжения.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "state_source.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* EN: Express an interior address as a region offset.
 * RU: Выразить внутренний адрес как смещение в области. */
static int displacement(const void *value, SourceRegion region, uint32_t *offset)
{
    uintptr_t at = (uintptr_t)value - (uintptr_t)region.data;
    if (!region.data || at < region.start || at >= region.size)
    {
        return 0;
    }
    *offset = (uint32_t)at;
    return 1;
}
/* EN: Find an original code address across already anchored modules.
 * RU: Найти адрес исходной инструкции среди закреплённых модулей. */
static int find_pc(const Capture *capture, const void *value, uint32_t *image, uint32_t *offset)
{
    for (size_t i = 0; i < capture->image_count; i++)
    {
        if (dvm_migration_pc_index(capture->images[i], value, offset))
        {
            *image = (uint32_t)i;
            return 1;
        }
    }
    return 0;
}


/* EN: Replace proven addresses with domain-relative coordinates.
 * RU: Заменить установленные адреса координатами внутри области. */
static int relocate(const Capture *capture, const void *value, int address, uint32_t *kind,
    uint32_t *index, uint32_t *offset)
{
    if (address == DVM_MIG_PC)
    {
        *kind = MigrationAddressPC;
        return find_pc(capture, value, index, offset);
    }
    for (unsigned i = 0; i < capture->frame_count; i++)
    {
        SourceRegion frame = dvm_migration_frame_region(&capture->frames[i]);
        if (address == DVM_MIG_FRAME ? value == frame.data : displacement(value, frame, offset))
        {
            *kind = MigrationAddressFrame;
            *index = capture->frame_count - i - 1;
            return 1;
        }
    }
    if (address == DVM_MIG_FRAME)
    {
        /* EN/RU: FRAME's temporary borrows a retired frame and has no live address.
         * Временная ячейка FRAME указывает на уже завершённый кадр. */
        return 1;
    }
    for (size_t i = 0; i < capture->count; i++)
    {
        if (displacement(value, capture->objects[i].region, offset))
        {
            *kind = MigrationAddressObject;
            *index = (uint32_t)i;
            return 1;
        }
    }
    return 0;
}
/* EN: Emit an entire region with zeroed address cells followed by sorted relocations.
 * RU: Записать область с нулевыми адресными ячейками и отсортированными правками. */
int dvm_migration_emit_region(Capture *capture, MigrationBytes *wire, SourceRegion region)
{
    if (region.size > UINT32_MAX || !dvm_migration_put(wire, (uint32_t)region.size))
    {
        return 0;
    }
    size_t start = wire->size;
    /* EN/RU: Copy only the value part of a frame. / Копировать только значения кадра. */
    Frame empty = {0};
    if ((region.start && !dvm_migration_append(wire, &empty, region.start)) ||
        !dvm_migration_append(wire, region.data ? region.data + region.start : NULL, region.size - region.start))
    {
        return 0;
    }
    size_t length = wire->size;
    uint32_t count = 0;
    if (!dvm_migration_put(wire, 0))
    {
        return 0;
    }
    for (size_t at = region.start; at + sizeof(void *) <= region.size; at += sizeof(void *))
    {
        int strong = dvm_migration_region_mapped(region, at);
        int address = dvm_migration_slot(&capture->target->migration, region.data + at);
        if (address < 0)
        {
            return 0;
        }
        if (!strong && !address)
        {
            if (region.start && at == REGRET * sizeof(WORD))
            {
                void *result;
                memcpy(&result, region.data + at, sizeof(result));
                if (result)
                {
                    return 0;
                }
            }
            continue;
        }
        void *value;
        uint32_t kind = 0, index = 0, offset = 0;
        memcpy(&value, region.data + at, sizeof(value));
        memset(wire->data + start + at, 0, sizeof(value));
        if (strong && value != H)
        {
            kind = MigrationStrong;
            if (address || !dvm_migration_source_object(capture, value, &index))
            {
                return 0;
            }
        }
        if (address && !relocate(capture, value, address, &kind, &index, &offset))
        {
            return 0;
        }
        if (kind)
        {
            if (!dvm_migration_put(wire, (uint32_t)at) || !dvm_migration_put(wire, kind) ||
                !dvm_migration_put(wire, index) || !dvm_migration_put(wire, offset))
            {
                return 0;
            }
            count++;
        }
    }
    for (unsigned i = 0; i < 4; i++)
    {
        wire->data[length + i] = (unsigned char)(count >> (8 * i));
    }
    return 1;
}
