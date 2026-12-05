/* Copyright (c) 2026 bhgv
 * EN: Borrowed source graph and identity mapping under retained debugger gates.
 * RU: Заимствованный граф источника и таблица идентичности под шлюзами отладчика.
 */
#ifndef DVM_MIGRATION_CAPTURE_H
#define DVM_MIGRATION_CAPTURE_H
#include "state.h"

/* EN/RU: Rooted bytes with an optional repeated pointer map. / Укоренённые байты с повторяемой картой. */
typedef struct SourceRegion
{
    const unsigned char *data; /* Borrowed from a frozen owner. */
    const Type *type; /* Borrowed descriptor for strong edges. */
    size_t size; /* Complete byte span. */
    size_t start; /* First portable byte, past any frame header. */
} SourceRegion;


/* EN/RU: A numbered graph node. / Узел с присвоенным индексом. */
typedef struct SourceObject
{
    const void *value; /* Borrowed native identity. */
    SourceRegion region; /* Value bytes and mapped references. */
    MigrationBytes binding; /* Owned symbolic link metadata when present. */
    uint32_t kind; /* Wire node category. */
    uint32_t scope; /* Image ordinal for typed storage or a Dis instance. */
    uint32_t descriptor; /* Type ordinal or linked module data node. */
    uint32_t count; /* Array elements or link exports. */
} SourceObject;


/* EN/RU: One graph across every active and reachable Dis module instance.
 * Один граф всех активных и достижимых экземпляров модулей Dis. */
typedef struct Capture
{
    const DebugTarget *target; /* Retained source owner. */
    DebugFrame frames[DVM_MIGRATION_FRAMES]; /* Innermost to outermost. */
    unsigned frame_count; /* Number of active Dis frames. */
    Module **images; /* Borrowed original parsed modules. */
    size_t image_count; /* Code identities already assigned. */
    size_t image_capacity; /* Native image-index allocation. */
    SourceObject *objects; /* Borrowed managed identities with owned metadata. */
    size_t count; /* Identities already assigned. */
    size_t capacity; /* Native object-index allocation. */
} Capture;


/* EN/RU: Resolve original code and descriptor indices. / Найти индексы исходного кода и дескрипторов. */
int dvm_migration_pc_index(const Module *, const void *, uint32_t *);
int dvm_migration_type_index(const Module *, const Type *, uint32_t *);

/* EN/RU: Intern original code, object identity or an already identified type.
 * Пронумеровать исходный код, объект либо известный тип. */
int dvm_migration_source_image_id(Capture *, Module *, uint32_t *);
int dvm_migration_source_object(Capture *, const void *, uint32_t *);
int dvm_migration_source_type(Capture *, const Type *, uint32_t *, uint32_t *);

/* EN/RU: Resolve all graph edges from known roots before encoding.
 * Разрешить все связи от известных корней перед кодированием. */
int dvm_migration_discover(Capture *, SourceRegion);
int dvm_migration_region_mapped(SourceRegion, size_t);

/* EN/RU: Return a checked stack region. / Вернуть проверенную область стека. */
SourceRegion dvm_migration_frame_region(const DebugFrame *);

/* EN/RU: Capture a checked, complete local or cross-module stack. / Снять полный локальный либо межмодульный стек. */
int dvm_migration_capture_frames(Capture *);

/* EN/RU: Encode a reconstructed binding using names and signatures. / Записать привязку по именам и подписям. */
int dvm_migration_source_binding(Capture *, SourceObject *, const Modlink *);

/* EN/RU: Serialize one region or a bounded binding blob. / Записать область либо ограниченный блок привязки. */
int dvm_migration_emit_region(Capture *, MigrationBytes *, SourceRegion);
#endif
