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
    const Module *import_owner; /* Exact original import table owner for a remote instance. */
    struct DVM_Provider *grant; /* Borrowed root from a rooted source capability shell. */
    struct DVM_ReturnedLease *proxy_lease; /* Borrowed from a persistent channel in the frozen graph. */
    const Type *channel_type; /* Typed element descriptor, resolved after graph discovery. */
    uint32_t count; /* Array elements or link exports. */
} SourceObject;


/* EN/RU: Frames of one retained resident. / Кадры одного остановленного резидента. */
typedef struct SourceMember
{
    const DebugTarget *target; /* Retained and locked throughout encoding. */
    DebugFrame frames[DVM_MIGRATION_FRAMES]; /* Innermost to outermost. */
    unsigned frame_count; /* Number of active Dis frames. */
    uint32_t parent; /* Prior member, or UINT32_MAX for the root. */
    uint32_t file_owner; /* First resident with the same descriptor view. */
    uint32_t private_files; /* Referenced capability descriptors of that view. */
} SourceMember;


/* EN/RU: One graph across every active and reachable Dis module instance.
 * Один граф всех активных и достижимых экземпляров модулей Dis. */
typedef struct Capture
{
    const DebugTarget *target; /* Current source owner or job root for shared data. */
    DebugFrame *frames; /* Current member's active frames. */
    unsigned frame_count; /* Current member's frame count. */
    SourceMember *members; /* Source resident descriptions. */
    size_t member_count; /* All acknowledged participants. */
    int file_tables; /* Export exact numbered views for separate tables or the desktop diagnostic scope. */
    int script_scope; /* The selected root owns an inherited script inbox. */
    Module **images; /* Borrowed original parsed modules. */
    size_t image_count; /* Code identities already assigned. */
    size_t image_capacity; /* Native image-index allocation. */
    SourceObject *objects; /* Borrowed managed identities with owned metadata. */
    size_t count; /* Identities already assigned. */
    size_t capacity; /* Native object-index allocation. */
    const unsigned char *alt_guards; /* Current active ALT's verified first guard. */
    size_t alt_guard_count; /* Number of guard cells in that frame. */
    struct DVM_Provider *ui_provider; /* Owned temporary provider for the native presentation cut. */
    struct DvmPairedRelay *ui_relay; /* Borrowed from ui_provider while building the projection. */
    const char *ui_document; /* Startup path held by the encoder. */
    uint32_t ui_input; /* Graph identity of the attached receive channel. */
    uint32_t ui_output; /* Graph identity of the attached send channel. */
    uint32_t ui_fresh; /* Preserve the original launch's choice of a new document. */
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

/* EN/RU: Borrow an exact FD identity from the frozen source view. / Заимствовать FD из остановленного вида. */
int dvm_migration_source_fd(const Capture *, SourceObject *, const void *);
int dvm_migration_source_is_fd(const Type *);

/* EN/RU: Describe locally owned channels and slices. / Описать местные каналы и срезы. */
int dvm_migration_source_channel(Capture *, SourceObject *, const Channel *);
int dvm_migration_emit_channel(Capture *, SourceObject *);

/* EN/RU: Capture a checked, complete local or cross-module stack. / Снять полный локальный либо межмодульный стек. */
int dvm_migration_capture_frames(Capture *);


/* EN: Locate the current ALT table in its verified compiler frame, when present.
 * RU: Найти активную таблицу ALT в её проверенном кадре компилятора, если она есть. */
int dvm_migration_source_alt(Capture *);

/* EN/RU: Encode a reconstructed binding using names and signatures. / Записать привязку по именам и подписям. */
int dvm_migration_source_binding(Capture *, SourceObject *, const Modlink *);

/* EN/RU: Serialize one region or a bounded binding blob. / Записать область либо ограниченный блок привязки. */
int dvm_migration_emit_region(Capture *, MigrationBytes *, SourceRegion);
#endif
