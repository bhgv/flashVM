/* Copyright (c) 2026 bhgv
 * EN: Native supervisor and frozen published-continuation debugging interfaces.
 * RU: Интерфейсы native supervisor и отладки frozen published continuation.
 */
#ifndef DVM_DEBUGGER_H
#define DVM_DEBUGGER_H
#include <stddef.h>
#include <stdint.h>

extern int dvm_debug_enabled; /* Immutable while VM owners exist; no execution-mode change. */
struct Prog;
struct REG;
struct Inst;
struct Module;
struct DVM_DiagnosticLocation;
struct DVM_LaunchHandoff;


/* EN/RU: Start private local socket/supervisor before VM startup; zero on refusal.
 * Запустить private local socket/supervisor до VM startup; ноль при отказе. */
int dvm_debug_start(const char *path);


/* EN/RU: Duplicate explicit private pipe FDs >=3; caller retains original FDs.
 * Дублировать explicit private pipe FDs >=3; originals остаются caller. */
int dvm_debug_start_fds(int input, int output, int events);


/* EN: Initialize the in-process registry before starting any VM owner.
 * RU: Инициализировать реестр внутрипроцессной отладки до запуска задач VM. */
int dvm_debug_start_local(void);


/* EN: Create one private 32-character hexadecimal session key in a 33-byte buffer.
 * RU: Создать приватный ключ сеанса из 32 hex-символов в буфере из 33 байт. */
int dvm_debug_local_key(char key[33]);


/* EN: Dispatch a command from a managed caller for a single authorized local run.
 * RU: Выполнить команду managed-задачи для одного локального сеанса по его ключу. */
void dvm_debug_local_command(const char *key, const char *line, char *output, size_t capacity);

/* EN: Create one owned notice scope for a new local launch; return zero on refusal.
 * RU: Создать область уведомлений нового запуска; ноль при отказе. */
int dvm_debug_local_events_open(const char *key);

/* EN: Return one while the provided key names a live notification scope.
 * RU: Вернуть один для ключа открытой области уведомлений. */
int dvm_debug_local_events_available(const char *key);

/* EN: Advance the existing private key's revision, never wait for readers.
 * RU: Продвинуть ревизию существующего ключа, не ожидая читателей. */
void dvm_debug_local_events_notice(const char *key);

/* EN: Revoke the supplied scope and wake its readers; late notices are ignored.
 * RU: Закрыть область и разбудить читателей; поздние события игнорируются. */
void dvm_debug_local_events_close(const char *key);

/* EN: Close all remaining scopes at supervisor quiescence.
 * RU: Закрыть все оставшиеся области при остановке супервизора. */
void dvm_debug_local_events_shutdown(void);

struct DVM_Cancel;
/* EN: Outside the guest heap wait for a revision after the copied key/cursor.
 * Positive revision on change, -1 on one-shot timeout (ms; -1 waits without a
 * deadline), zero on revoke, invalid cursor or cancellation; cancel is borrowed.
 * RU: Вне кучи ждать ревизию после key/after. Положительная при изменении,
 * -1 при сроке timeout (мс; -1 бессрочно), ноль при закрытии/отмене/неверном key. */
int64_t dvm_debug_local_events_recv(const char *key, int64_t after, int timeout, struct DVM_Cancel *cancel);



/* EN/RU: Wake frozen continuations and join supervisor before collector shutdown.
 * Разбудить frozen continuations и завершить supervisor до collector shutdown. */
void dvm_debug_quiesce(void);


/* EN/RU: Free native registry only after all VM owners join; no managed references.
 * Удалить native registry только после join всех VM owners; без managed references. */
void dvm_debug_destroy(void);


/* EN: Bind the permanent owner to its PID and independent launch root. Return zero on allocation failure.
 * RU: Привязать владельца к PID и корню независимого запуска. При отказе выделения вернуть ноль. */
int dvm_debug_reload_configure(const char *entry, const struct DVM_LaunchHandoff *mounted);
void dvm_debug_reload_root(int pid, const char *path);
int dvm_debug_bind(int pid, int migration_job, const char *key, int entry);


/* EN: Request a root stop before its first instruction. Call before VM owners start.
 * RU: Запросить остановку корня перед первой инструкцией. Вызвать до запуска задач. */
void dvm_debug_pause_entry(void);


/* [GC:] EN: Copy metadata from a caller-owned loaded module. If supplied, move the private
 * compiled symbol bytes from *symbols into the debugger cache. No module reference is retained.
 * RU: Скопировать метаданные загруженного модуля вызывающего. При наличии перенести частные
 * байты символов из *symbols в кэш отладчика. Ссылка на модуль не сохраняется. */
void dvm_debug_loaded_module(const struct Module *module, unsigned char **symbols, size_t size);


/* EN: Retain a copied source map for one local launch, or retire it by key.
 * RU: Удержать скопированную карту исходников локального запуска либо удалить её по ключу. */
void dvm_debug_local_module(const char *key, const struct Module *module, unsigned char **symbols, size_t size);
void dvm_debug_local_module_drop(const char *key);


/* EN/RU: Withdraw this owner's card before its process storage disappears.
 * Снять карточку своего owner до удаления памяти процесса. */
void dvm_debug_retire(void);


/* EN: Copy current owner instruction/REG/display location while ACTIVE. No managed
 * reference escapes. The opcode is sampled before execution, never PC-1 guessed.
 * RU: Копировать instruction/REG/display location своего owner в ACTIVE.
 * Managed references не выходят. Opcode снимается до исполнения, без PC-1 guess. */
void dvm_debug_instruction(const struct REG *registers,
                           const struct Inst *instruction,
                           const struct DVM_DiagnosticLocation *location);


/* EN/RU: Set original fault text before handler/unwind; force retained debug stop.
 * Сохранить original fault text до handler/unwind; запросить retained debug stop. */
void dvm_debug_fault(const char *message);


/* EN/RU: Mark the instruction as executing; only boundary stops permit step.
 * Отметить instruction execution; step разрешён только на boundary stop. */
void dvm_debug_instruction_enter(void);


/* EN/RU: Record an unreleasable fault honestly, without claiming retained memory.
 * Отметить unreleasable fault без ложного обещания retained memory. */
void dvm_debug_stop_refused(void);


/* EN/RU: Record continued unhandled guest errors without stopping unrelated guests.
 * Учесть continued unhandled guest errors без остановки остальных guests. */
void dvm_debug_unhandled(void);
int dvm_debug_exit_status(void);


/* EN/RU: Copy flags for this owner; pause/terminate are asynchronous native commands.
 * Читать flags своего owner; pause/terminate — асинхронные native команды. */
int dvm_debug_requested(void);
int dvm_debug_terminated(void);

/* EN: Read this owner's interpreter policy at a checked dispatch boundary.
 * RU: Прочитать режим интерпретатора владельца на проверенной границе инструкции. */
int dvm_debug_interpreter_only(void);

/* EN: Publish the engine that completed this owner's most recent opcode.
 * RU: Опубликовать режим, завершивший последнюю инструкцию владельца. */
void dvm_debug_completed_engine(int engine);


/* [GC:] EN: Owner publishes registers only after NATIVE release. Its live C
 * continuation and process root keep storage alive until the matching gate.
 * RU: Owner публикует registers только после NATIVE release. Live C continuation
 * и process root удерживают память до matching gate. */
void dvm_debug_native_publish(struct Prog *process, const struct REG *registers);


/* [GC:] EN: Block NATIVE->ACTIVE while paused; release no source roots and reload
 * no registers. The supervisor may inspect the frozen publication under its lock.
 * RU: Задержать NATIVE->ACTIVE при pause; не снимать roots и не загружать REG.
 * Supervisor может исследовать frozen publication под её lock. */
void dvm_debug_native_gate(struct Prog *process);


/* EN: Park an idle resident, or return 1 to reconsider its queued wait for migration.
 * reconsider selects whether a migration request may reopen this idle gate.
 * RU: Удержать простаивающего резидента или вернуть 1 для проверки его ожидания.
 * reconsider разрешает открыть шлюз простоя при запросе переноса. */
int dvm_debug_idle_gate(struct Prog *process, int reconsider);
#endif
