/* Copyright (c) 2026 bhgv
 * EN: Expose one scoped module reference as a positioned byte-oriented handle.
 * RU: Представление одной контекстной ссылки на модуль через позиционный байтовый дескриптор.
 */
#ifndef STYXRPC_MODULE_REF_PORT_H
#define STYXRPC_MODULE_REF_PORT_H
#include "styxrpc/module_ref.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STYXRPC_REF_PORT_CAPTURE 1U /* First write: opcode, writable byte, canonical path. */
#define STYXRPC_REF_PORT_ADOPT 2U   /* First write: opcode, then the complete named frame. */
#define STYXRPC_REF_PORT_CAPTURE_LOCAL 3U /* CAPTURE format, for the opposite local owner. */
#define STYXRPC_REF_PORT_CAPTURE_TYPED 4U /* First write: opcode, writable, kind, path. */
#define STYXRPC_REF_PORT_CAPTURE_LOCAL_TYPED 5U /* Typed capture of the opposite local owner. */
#define STYXRPC_REF_PORT_FRAME 4U   /* Read offset of the complete tagged descriptor. */

typedef struct StyxRpcModuleRefPort StyxRpcModuleRefPort; /* Retains the remote mount and owns any opened file. */

/* EN: Open a local export with the descriptor's exact path, Qid and permissions.
 * Write an owned file to the zeroed out on OK. Leave it empty on failure.
 * RU: Открыть местный экспорт по точным пути, Qid и правам дескриптора.
 * При OK передать свой файл в обнулённый out. При отказе оставить out пустым. */
typedef StyxRpcIoOutcome (*StyxRpcModuleRefLocalOpen)(void *context, const StyxRpcModuleRef *ref,
    StyxRpcFile *out);


/* EN: Open the path and mode in ref, supplying its exact issued Qid in ref->node.
 * Write an owned file to zeroed out on OK. Keep path and mode unchanged.
 * RU: Открыть путь с режимом из ref и сохранить выданный Qid в ref->node.
 * При OK передать собственный файл в обнулённый out. Сохранить путь и режим. */
typedef StyxRpcIoOutcome (*StyxRpcModuleRefLocalCapture)(void *context, StyxRpcModuleRef *ref,
    StyxRpcFile *out);


/* EN: Pin issuer and copy the connection scope for the selected owner. Return an unbound port.
 * RU: Удержать подключение issuer и скопировать область для выбранного владельца. Вернуть пустой порт. */
StyxRpcModuleRefPort *styxrpc_module_ref_port_open(struct StyxClient *issuer, unsigned owner, const void *scope);


/* EN: Also accept the opposite, local owner. Borrow resolver state through port close.
 * A NULL local callback limits adoption to the ordinary issuer.
 * RU: Принимать также встречного местного владельца. Заимствовать контекст до закрытия порта.
 * Колбэк local, равный NULL, ограничивает приём обычным удалённым владельцем. */
StyxRpcModuleRefPort *styxrpc_module_ref_port_open_paired(struct StyxClient *issuer, unsigned owner,
    const void *scope, StyxRpcModuleRefLocalOpen local, void *context);


/* EN: Enable both local capture and adoption in a paired port. Local capture needs both callbacks.
 * The port borrows context until closed and retains issuer as with open_paired.
 * RU: Разрешить захват и приём местных ссылок на парном порту. Для захвата нужны оба колбэка.
 * Порт заимствует context до закрытия и удерживает issuer как при open_paired. */
StyxRpcModuleRefPort *styxrpc_module_ref_port_open_owned(struct StyxClient *issuer, unsigned owner,
    const void *scope, StyxRpcModuleRefLocalOpen local, StyxRpcModuleRefLocalCapture capture, void *context);


/* EN: Read a complete typed value at zero, or a descriptor fragment at FRAME and above.
 * Serialize use of port. Value I/O can wait for its issuer. Confirm the byte count in used.
 * RU: Прочитать целое типизированное значение с нуля или фрагмент дескриптора с FRAME и далее.
 * Использовать порт последовательно. Чтение значения может ждать владельца. used получает число байтов. */
StyxRpcIoOutcome styxrpc_module_ref_port_read(StyxRpcModuleRefPort *port, uint64_t offset,
    void *bytes, size_t size, size_t *used);


/* EN: Bind with one complete offset-zero command, or replace one complete typed value on the bound port.
 * ADOPT validates the frame and defers opening. Capture commands retain an exact file.
 * RU: Привязать полной командой с нуля либо заменить целое значение привязанного порта.
 * ADOPT проверяет кадр и откладывает открытие. Команды захвата удерживают точный файл. */
StyxRpcIoOutcome styxrpc_module_ref_port_write(StyxRpcModuleRefPort *port, uint64_t offset,
    const void *bytes, size_t size);


/* EN: Read a whole value or a descriptor fragment with optional stop(state).
 * Clear used on failure. A stopped remote value read retires only its fid.
 * RU: Прочитать целое значение или часть описателя с stop(state).
 * При отказе обнулить used. Отмена удалённого чтения освобождает только его fid. */
StyxRpcIoOutcome styxrpc_module_ref_port_read_until(StyxRpcModuleRefPort *port, uint64_t offset,
    void *bytes, size_t size, size_t *used, StyxRpcVfsStop stop, void *state);


/* EN: Bind or replace a value with optional stop(state). Preserve the bound
 * descriptor when an assignment loses acknowledgement, returning UNCERTAIN.
 * RU: Привязать описатель либо изменить значение с stop(state). При потере
 * подтверждения сохранить описатель и вернуть UNCERTAIN. */
StyxRpcIoOutcome styxrpc_module_ref_port_write_until(StyxRpcModuleRefPort *port, uint64_t offset,
    const void *bytes, size_t size, StyxRpcVfsStop stop, void *state);


/* EN: Consume port. Remote clunk is deferred, local close follows its VFS contract. NULL is allowed.
 * RU: Освободить порт. Удалённый clunk отложен, местный close следует контракту VFS. NULL допустим. */
void styxrpc_module_ref_port_close(StyxRpcModuleRefPort *port);

#ifdef __cplusplus
}
#endif
#endif
