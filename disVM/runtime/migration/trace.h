/* Copyright (c) 2026 bhgv
 * EN: Source-owner provenance for the native addresses excluded from Dis GC maps.
 * RU: Происхождение адресов владельца, отсутствующих в картах GC Dis.
 */
#ifndef DVM_MIGRATION_TRACE_H
#define DVM_MIGRATION_TRACE_H
#include <stddef.h>

struct REG;
struct Modlink;
struct Module;
struct Alt;
struct MigrationSlot;
struct MigrationBinding;

/* EN/RU: Private owner ledger pinned by a retained debugger gate. / Журнал владельца под удержанным шлюзом отладчика. */
typedef struct MigrationTrace
{
    struct MigrationSlot *slots; /* Native-only locations, never sent on the wire. */
    size_t count;
    size_t capacity;
    struct MigrationBinding *bindings; /* Reconstructible native imports. */
    size_t binding_count;
    size_t binding_capacity;
    const char *failure; /* First opcode outside the portable snapshot profile. */
    unsigned opcode;
    void *write; /* Decoded store site borrowed only for this opcode. */
    const void *copy; /* Source span of a validated bulk copy, otherwise NULL. */
    size_t width; /* Number of bytes changed on successful completion. */
    int address;
} MigrationTrace;

/* EN: Classify this decoded opcode before its first side effect.
 * RU: Классифицировать декодированную инструкцию до побочного эффекта. */
void dvm_migration_trace_begin(MigrationTrace *, unsigned, const struct REG *);

/* EN: Update the address ledger after the opcode succeeds.
 * RU: Обновить журнал адресов после успешной инструкции. */
void dvm_migration_trace_end(MigrationTrace *);

/* EN: Save the validated bulk operands until the instruction's completion gate.
 * RU: Сохранить проверенные операнды копирования до шлюза завершения инструкции. */
void dvm_migration_trace_copy(MigrationTrace *, const void *source, void *target, size_t);

/* EN: Record the resolved module from a checked import instruction.
 * RU: Сохранить модуль, полученный в проверенной инструкции импорта. */
void dvm_migration_trace_bind(MigrationTrace *, const struct Module *, const struct Modlink *, int);

/* EN: Forget addresses in a checked frame about to be retired.
 * RU: Удалить адреса проверенного кадра перед его освобождением. */
void dvm_migration_trace_pop(MigrationTrace *, void *, size_t);

/* EN: Drop native bookkeeping when the source owner retires.
 * RU: Освободить журнал после завершения владельца. */
void dvm_migration_trace_clear(MigrationTrace *);

/* EN: Return the current address kind for this exact borrowed native cell.
 * RU: Вернуть вид адреса для конкретной заимствованной ячейки. */
int dvm_migration_slot(const MigrationTrace *, const void *);

/* EN: Return the recorded import-table ordinal for a live native binding.
 * RU: Вернуть зафиксированный индекс таблицы импортов живой привязки. */
int dvm_migration_import(const MigrationTrace *, const struct Modlink *, const struct Module **owner);


/* EN: Record ALT's raw, borrowed guard values until their cells are overwritten.
 * RU: Записать заимствованные значения веток ALT до перезаписи их ячеек. */
void dvm_migration_trace_alt(MigrationTrace *, const struct Alt *, size_t count);

enum
{
    DVM_MIG_ADDRESS = 1, /* LEA or array interior. */
    DVM_MIG_FRAME = 2, /* Synthetic frame temporary may outlive its callee. */
    DVM_MIG_PC = 3, /* Logical Dis code address produced by MOVPC. */
    DVM_MIG_BORROWED = 4, /* Raw ALT channel/array identity owned by another cell. */
};
#endif
