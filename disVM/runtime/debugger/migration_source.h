/* Copyright (c) 2026 bhgv
 * EN: Keep exact module images for an explicitly enabled migration source.
 * RU: Сохранять точные образы модулей явно включённого источника переноса.
 */
#ifndef DVM_MIGRATION_SOURCE_H
#define DVM_MIGRATION_SOURCE_H
#include <stddef.h>
#include <stdint.h>

struct Module;
struct DebugTarget;
struct REG;
struct Modlink;
struct Frame;
struct Type;
struct Inst;
struct Alt;
struct Prog;
struct DVM_Cancel;

extern int dvm_migration_source_enabled; /* Set by the host CLI before the first load. */

/* EN: Copy parsed bytes into this private module before registry publication.
 * RU: Скопировать разобранные байты в частный модуль до публикации в реестре. */
void dvm_migration_source_image(struct Module *module, const unsigned char *image, size_t size);

/* EN: Respond with a pointer-free frame description or a slice of its code.
 * The native inspector holds the acknowledged debugger gate and ACTIVE claim.
 * RU: Вернуть описание кадра без указателей или срез кода под подтверждённым
 * захватом отладчика и допуском ACTIVE инспектора. */
void dvm_migration_source_inspect(struct DebugTarget *target, const char *command,
    char *output, size_t capacity);
/* EN: Track an opted-in owner's decoded native address stores.
 * RU: Отслеживать декодированные записи адресов явно включённого владельца. */
void dvm_debug_migration_begin(unsigned, const struct REG *);
void dvm_debug_migration_end(int translated);

/* EN: Publish the active owner's checked bulk spans. The instruction may still retry.
 * RU: Опубликовать проверенные области активного владельца. Инструкция ещё может повториться. */
void dvm_debug_migration_copy(const void *source, void *target, size_t size);

/* EN: Record the admitted ALT's non-owning guard cells.
 * RU: Записать заимствованные ячейки веток допущенного ALT. */
void dvm_debug_migration_alt(const struct Alt *, size_t count);

/* EN: Track a checked import and a frame about to retire.
 * RU: Зафиксировать проверенный импорт и удалить завершающийся кадр. */
void dvm_debug_migration_import(const struct Module *, const struct Modlink *, int);
void dvm_debug_migration_pop(struct Frame *, struct Type *);

/* EN: Remember a generated builtin's checked output span until it returns.
 * RU: Запомнить проверенную область результата builtin до возврата. */
void dvm_debug_migration_return_span(const void *frame, void *result, size_t size);

/* EN: Account for a checked builtin's return into a guest cell.
 * RU: Учесть возврат проверенной нативной функции в ячейку гостя. */
void dvm_debug_migration_native_return(struct Frame *, struct Type *);
/* EN/RU: Control a source group through private debugger gates. / Управлять группой через приватные шлюзы отладки. */
int dvm_debug_migration_freeze(int root, int *ready);
int dvm_debug_migration_fence(int root, unsigned long sequence);

/* EN: Check whether a retained boundary has no prepared, unentered call frame.
 * RU: Проверить, что на удержанной границе нет подготовленного кадра ещё не начатого вызова. */
int dvm_debug_migration_stack_ready(const struct DebugTarget *target);

enum
{
    DVM_MIGRATION_SEAL, /* Retain every original owner but prevent debugger resume. */
    DVM_MIGRATION_RELEASE, /* Clear that protection after a conclusive refusal. */
    DVM_MIGRATION_WITHDRAW, /* Retire protected owners after confirmed destination publication. */
    DVM_MIGRATION_RETIRE /* Retire an unsealed group via the original manual protocol. */
};

/* EN: Apply an action to the root PID's exact paused snapshot sequence. Return zero if its identity changed.
 * RU: Применить действие к точной остановке корня. Вернуть ноль, если идентичность изменилась. */
int dvm_debug_migration_change(int root, unsigned long sequence, int action);

/* EN: Register a borrowed cancel source for a native wait with replayable idle behavior.
 * RU: Зарегистрировать заимствованный источник отмены нативного ожидания, которое можно продолжить. */
void dvm_debug_migration_interruptible(struct DVM_Cancel *);

/* EN: Clear the owner's wait registration and report whether migration requested its wake.
 * RU: Снять регистрацию ожидания и сообщить, запрашивал ли перенос его пробуждение. */
int dvm_debug_migration_interrupted(struct DVM_Cancel *);


/* EN: Borrow this owner's admitted Dis PC if its matching wait has reached the idle turn.
 * RU: Заимствовать допущенный PC этого владельца, если соответствующее ожидание дошло до простоя. */
struct Inst *dvm_debug_migration_wait_pc(const struct REG *, unsigned opcode);


/* EN: Remember the order of the last withdrawn wait on its permanent owner.
 * RU: Сохранить порядок последнего снятого ожидания на его постоянном владельце. */
void dvm_debug_migration_wait_order(uint64_t order);


/* EN: Record local queue publication while the existing channel mutex is held.
 * RU: Записать постановку в локальную очередь под существующим мьютексом каналов. */
void dvm_runtime_migration_wait_registered(struct Prog *);
#endif
