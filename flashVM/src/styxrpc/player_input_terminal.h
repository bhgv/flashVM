/* Copyright (c) 2026 bhgv
 * EN: Lifetime of a terminal-local DVI1 publication, not a local guest route.
 * RU: Жизненный цикл локального DVI1-провайдера без прямого ввода гостя.
 */
#ifndef FLASHVM_PLAYER_INPUT_TERMINAL_H
#define FLASHVM_PLAYER_INPUT_TERMINAL_H

typedef struct FVM_PairedTerminalInput FVM_PairedTerminalInput; /* Owned server and source. */
struct DvmSdlInput;


/* EN: Consume the separately delegated connected FD on every outcome.
 * Start one server thread with unbound source. NULL on failure/no window build.
 * RU: Принять отдельный связанный FD при любом исходе. Запустить поток
 * сервера с непривязанным источником. NULL при ошибке/сборке без окна. */
FVM_PairedTerminalInput *fvm_paired_terminal_input_start(int fd, unsigned contacts);


/* EN: Borrow the source until destroy. Never give it to the guest VM.
 * RU: Заимствовать источник до destroy. Не передавать VM гостя. */
struct DvmSdlInput *fvm_paired_terminal_input_source(FVM_PairedTerminalInput *terminal);


/* EN: Withdraw, interrupt and join server, then free source. Call from
 * owner after detaching all window references. NULL accepted.
 * RU: Отозвать, прервать и дождаться сервера, освободить источник.
 * Вызвать у владельца после отвязки окон. NULL допустим. */
void fvm_paired_terminal_input_destroy(FVM_PairedTerminalInput *terminal);
#endif
