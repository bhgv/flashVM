/* Copyright (c) 2026 bhgv
 * EN: Scalar native 9P client boundary, using original Inferno codecs internally.
 * RU: Скалярная native-граница 9P client с исходными кодеками Inferno внутри.
 */
#ifndef STYX_CLIENT_H
#define STYX_CLIENT_H
#include "walk.h"
#include "file.h"
#include "phy.h"

/* EN/RU: Export C linkage to native C++ callers; keep the existing C ABI.
 * C linkage для native C++ callers; существующий C ABI сохраняется. */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct StyxClient StyxClient; /* Owned connection reference. */
/* EN: Copy occupied and available tag capacity under the client mux lock, without I/O.
 * RU: Скопировать занятые теги и ёмкость под замком клиента, без I/O. */
int styxclienttagcounts(StyxClient *client, unsigned *occupied, unsigned *capacity);


typedef struct StyxCancel StyxCancel; /* Owned sticky native cancellation capability. */
typedef struct StyxFid StyxFid; /* Owned independent remote fid and connection pin. */


/* EN/RU: Native stream callbacks; positive bounded counts,0 EOF,-1 error.
 * Host supplies bounded I/O/deadline and trusted connection; no guest callbacks.
 * close consumes state once without waiting for protocol or external work. Code/state live until close. No implicit authentication.
 * Native stream callbacks; host задаёт bounded I/O и доверенное соединение. */
typedef struct StyxTransport
{
    void *state; /* Owned stream state, no VM pointers. */
    long (*read)(void *, void *, size_t); /* Borrow bytes for one native receive. */
    long (*write)(void *, const void *, size_t); /* Borrow bytes for one native send. */
    void (*close)(void *); /* Consuming stream teardown. */
    int (*begin)(void *); /* Establish one total RPC I/O deadline;0 refuses before wire effects. */
} StyxTransport;


/* EN: Consume the valid transport and negotiate msize from 256 bytes through INT_MAX
 * within host allocation limits. Attach with NOFID. Serialize creation. Own the result or get NULL.
 * RU: Принять корректный транспорт, согласовать msize от 256 байт до INT_MAX с учётом
 * памяти и выполнить attach с NOFID. Вызов последовательный. Результат во владение или NULL. */
StyxClient *styxclientmount(const StyxTransport *transport, unsigned msize, const char *user, const char *name);


/* EN/RU: Consume connected POSIX stream fd always; independent native owner supports
 * up to limit1..128 outstanding RPCs. timeout1..120000ms per request, then at most
 * one extra timeout interval for flush. No transport authentication is implied.
 * Принять connected POSIX fd; отдельный native owner, bounded RPC/flush. */
StyxClient *styxclientmountfd(int fd, unsigned msize, const char *user, const char *name, unsigned timeout, unsigned limit);


/* EN/RU: Consume owned connected reliable ordered byte-stream PHY on every outcome; owned client/NULL.
 * Uses the same native multiplex/heartbeat/cancel engine as mountfd, with no fd requirement.
 * Ordinary single 9P session: limit bounds outstanding RPCs, never enables P9MX/reverse sessions.
 * Driver callbacks remain native-only; stream adaptations must precede this admission boundary.
 * Принять connected reliable ordered stream PHY всегда; свой client/NULL, общий native engine,
 * без fd requirement; limit ограничивает RPC одной сессии, не включает P9MX.
 * Packet/reliability adaptations должны предшествовать этому уровню. */
StyxClient *styxclientmountphy(RemotePhy *phy, unsigned msize, const char *user, const char *name,
    unsigned timeout, unsigned limit);


/* EN/RU: Explicit negotiated S-record history profile around unchanged Styx frames; consumes PHY always.
 * Both endpoints must enable the profile. tag is a nonzero direction-local assignment in tag0 controls.
 * No raw fallback/dial/authentication; active history must have exportable VM identities.
 * Явный S-record history profile, PHY принят всегда; обе стороны включают profile, tag согласуется через tag0.
 */
StyxClient *styxclientwalkmountphy(RemotePhy *phy, unsigned msize, const char *user, const char *name,
    unsigned timeout, unsigned limit, unsigned long tag);


/* EN/RU: Copy acknowledged fixed server projection identity,1/0; no I/O or new authority, inputs borrowed.
 * Скопировать acknowledged server projection identity,1/0; без I/O/new authority, inputs borrowed.
 */
int styxclientwalktarget(StyxClient *client, WalkEntity *root);


/* EN/RU: Probe active destination state before crossing a negotiated stream, without pushing it or doing I/O.
 * Raw profile returns WALK_OK. base/path identify the retained root, operation/detail follow walk.h; WALK_* result.
 * Проверить active destination до negotiated stream, без push/I/O; raw profile WALK_OK. base/path — retained root.
 */
int styxclientwalkprobe(StyxClient *client, StyxFid *base, const char *relative, unsigned operation, const char *detail);


/* EN/RU: Borrow live client;1 explicitly bidir-session carrier/0 ordinary or NULL.
 * This immutable local capability is neither reverse-server liveness nor access authority.
 * Borrow live client;1 bidir-session carrier/0 ordinary/NULL, не liveness/authority. */
int styxclientbidir(StyxClient *client);


#define STYX_ERRORS_OPAQUE 0U /* Default: no remote text implies absence. */
#define STYX_ERRORS_INFERNO 1U /* Explicit exact Inferno Enonexist vocabulary for lookup only. */


/* EN/RU: Select known error vocabulary before sharing client or allocating walk fids;1/0.
 * No I/O/authentication, unknown profile/late change refuses. Default is OPAQUE.
 * Host attests server vocabulary, not access rights; partial walks never imply absence.
 * Выбрать словарь ошибок до sharing/walk;1/0, без I/O/auth. Default OPAQUE;
 * unknown/late change refused, partial walk не означает absence. */
int styxclienterrorprofile(StyxClient *client, unsigned profile);


/* EN/RU: Root-relative lookup with per-call copied absence, owned fid/NULL; missing required.
 * Borrow client/path/cancel through return. Missing1 only exact acknowledged Inferno
 * Enonexist under explicit profile; all other failures leave missing0. Inferno lookup
 * walks one component per RPC so a partial Rwalk cannot erase the failure reason.
 * Native PHY or legacy supported; non-NULL cancel requires PHY owner. No data retry.
 * Root-relative lookup, свой fid/NULL, required missing;1 только explicit Inferno
 * Enonexist, прочие ошибки0. Inputs borrowed, по одному компоненту под Inferno profile. */
StyxFid *styxclientlookup(StyxClient *client, const char *path, StyxCancel *cancel, int *missing);


/* EN/RU: Same lookup from caller-pinned unopened base; serialize its open/clunk through return.
 * Тот же lookup от pinned unopened base; open/clunk сериализованы до return. */
StyxFid *styxclientlookupfrom(StyxFid *base, const char *path, StyxCancel *cancel, int *missing);


/* EN/RU: Configure carrier-owner heartbeat without protocol wait;1/0. All zeros disables.
 * idle/reply1..120000ms, misses2..16; NULL/legacy/terminal/invalid refuses unchanged.
 * One probe retains its tags/deadline through reconfiguration or disabling.
 * Настроить carrier-owner heartbeat без ожидания;1/0, три нуля отключают будущие probes. */
int styxclientkeepalive(StyxClient *client, unsigned idle, unsigned reply, unsigned misses);


/* EN: Pin a borrowed live client without waiting for protocol I/O. Return 1
 * on success, 0 for NULL or overflow. Release the pin with styxclientfree.
 * RU: Удержать заимствованный клиент без ожидания обмена. Результат 1 при
 * успехе, 0 для NULL или переполнения. Освободить ссылку через styxclientfree. */
int styxclientretain(StyxClient *client);


/* EN/RU: Explicit shutdown on native I/O worker, may wait for native owner retirement.
 * No guest execution/pause; final clientfree itself remains nonwaiting.
 * Явный native shutdown может ждать owner retirement; clientfree не ждёт. */
void styxclientshutdown(StyxClient *client);


/* EN/RU: Owned sticky cancellation token/NULL; request is nonwaiting and thread-safe.
 * One admitted operation per token; admitted operation retains it independently.
 * Caller can free after admission; freeing alone does not request cancellation.
 * Свой sticky token/NULL; request thread-safe и без ожидания, один operation/token. */
StyxCancel *styxcancelcreate(void);


/* EN/RU: Request sticky cancellation from a retained native capability; no protocol wait.
 * Запросить sticky cancellation с retained capability; без protocol wait. */
void styxcancelrequest(StyxCancel *cancel);


/* EN/RU: Consume caller token ref; admitted work retains its own ref, no implicit cancel.
 * Поглотить caller token ref; admitted work имеет свою ref, без implicit cancel. */
void styxcancelfree(StyxCancel *cancel);


/* EN: Read the local liveness snapshot. Return 1 for a live transport, 0 for
 * NULL or terminal failure/closure. A sequential client reads it independently
 * of any active RPC. Only the reported state is checked.
 * RU: Прочитать локальное состояние связи. Результат 1 для активной сессии,
 * 0 для NULL, ошибки или закрытия. Последовательный клиент читает состояние
 * независимо от текущего запроса. Проверяется только объявленное состояние. */
int styxclientalive(StyxClient *client);


/* EN/RU: Copy immutable attached root kind,1 directory/0 file/-1 NULL or auth root.
 * Caller retains client; no protocol request or mutable server metadata query.
 * Копировать immutable attach root kind:1 directory/0 file/-1 invalid; без protocol request. */
int styxclientrootdirectory(StyxClient *client);


#define STYX_LINK_FAILED 1 /* Terminal transport/framing failure. */
#define STYX_LINK_CLOSED 2 /* Explicit native shutdown, not normal final owner drop. */
typedef struct StyxWatch StyxWatch; /* Owned native terminal subscription. */

#define STYX_LINK_READY 3 /* Responsive/initial source; heartbeat success after suspicion. */
#define STYX_LINK_SUSPECT 4 /* Sent probe has missed a response window, connection retained. */
#define STYX_LINK_STALLED 5 /* Probe cannot finish sending within a send window. */
#define STYX_LINK_TIMEOUT 6 /* Heartbeat policy exhausted; does not prove remote death. */


/* EN/RU: Copied local connection observation, no permission or remote object identity.
 * Копия local observation соединения, без permissions/remote object identity. */
typedef struct StyxLinkEvent
{
    unsigned long long generation; /* Monotonic local observation version, initially1. */
    int state; /* STYX_LINK_*; timeout is policy failure rather than proof of death. */
} StyxLinkEvent;


/* EN/RU: Native nonwaiting observation outside source/client/engine locks; no guest,
 * provider/transport I/O or target wait. Nonblocking native readiness is allowed.
 * Native observation вне locks; без guest/provider/transport I/O/target wait;
 * nonblocking native readiness разрешён. */
typedef void (*StyxLinkRecv)(void *state, const StyxLinkEvent *event);


/* EN/RU: Own state only on success; persistent watch/NULL, immediate current snapshot.
 * Caller pins client; ordered generations fence replay racing with native delivery.
 * Detach with clientunwatch; release follows all admitted callbacks, no guest calls.
 * Persistent watch/NULL принимает state при успехе; snapshot немедленно, generations ordered. */
StyxWatch *styxclientobserve(StyxClient *client, StyxLinkRecv recv, void *state, void (*release)(void *));


/* EN/RU: Copy local latest observation without I/O;1/0, output untouched on invalid input.
 * Копировать latest local observation без I/O;1/0, invalid не меняет output. */
int styxclientlink(StyxClient *client, StyxLinkEvent *output);


/* EN/RU: Nonwaiting native terminal delivery outside source/client/engine locks.
 * May copy an event/unsubscribe, never perform provider/transport I/O, guest calls or wait for a target.
 * Nonblocking native readiness notification is allowed.
 * Native terminal callback вне locks; без provider/transport I/O/guest calls/target wait;
 * native readiness signal разрешён. */
typedef void (*StyxTerminal)(void *state, int reason);


/* EN/RU: Adopt state only on success, owned watch/NULL; terminal state replays once.
 * At most256 live watcher nodes/client. Retain client while registering. State
 * outlives already admitted callbacks; release runs after final unsubscribe/flight.
 * Принять state только при успехе; свой watch/NULL, sticky terminal replay. */
StyxWatch *styxclientwatch(StyxClient *client, StyxTerminal notify, void *state, void (*release)(void *));


/* EN/RU: Consume watch without waiting; an already admitted callback may finish.
 * Поглотить watch без ожидания; admitted callback может завершиться позже. */
void styxclientunwatch(StyxWatch *watch);


/* EN/RU: Drop connection reference after callers retire; live fids pin transport.
 * Final release closes transport once; server retires root on disconnect. NULL allowed.
 * Поглотить ссылку; live fids удерживают transport; NULL допустим. */
void styxclientfree(StyxClient *client);


/* EN/RU: Walk canonical relative path, dot for root; owned independent fid/NULL.
 * Reject absolute/empty/dotdot/embedded dot components before wire I/O. Multiple
 * MAXWELEM batches preserve the same new fid. Calls serialized by connection mutex.
 * Пройти canonical relative path; свой fid/NULL, без выхода выше root. */
StyxFid *styxclientwalk(StyxClient *client, const char *relative);


/* EN/RU: Walk from a borrowed pinned unopened fid; dot clones, owned independent result/NULL.
 * Serialize base open/clunk against this call; concurrent walks are allowed. File descendants
 * and unsafe paths refuse before wire effects. No fallback to the original attach pathname.
 * Пройти от pinned unopened fid; dot клонирует, свой result/NULL; без fallback к attach pathname. */
StyxFid *styxclientwalkfrom(StyxFid *base, const char *relative);


/* EN/RU: Cancellable logical walk for native PHY clients; owned fid/NULL, required result.
 * One outer token covers all MAXWELEM fragments and cannot be reused. Result uses
 * StyxTransfer with count0; success means the complete walk was acknowledged.
 * Failure cleanup is native detached best-effort clunk, never a caller RPC wait.
 * Base overload borrows a pinned unopened fid; same confinement as walkfrom.
 * Отменяемый logical walk; свой fid/NULL, required result, count0; token один на все
 * fragments. Cleanup без RPC wait caller; base удержан и unopened на время вызова. */
StyxFid *styxclientwalkcancel(StyxClient *client, const char *relative, StyxCancel *cancel, StyxTransfer *result);
StyxFid *styxclientwalkfromcancel(StyxFid *base, const char *relative, StyxCancel *cancel, StyxTransfer *result);


/* EN/RU: Open unopened fid in mode0/1/2 without create/truncate;1/0.
 * Caller serializes a fid's calls. Ropen iounit limits every later chunk.
 * An unacknowledged sent open fences later open/data calls; stat/clunk remain allowed.
 * Открыть fid без create/truncate;1/0, iounit ограничивает chunk. Sent open без
 * acknowledgement запрещает повторный open/data; stat/clunk остаются доступны. */
int styxclientopen(StyxFid *fid, int mode);


/* EN: Return the effective one-request data limit in bytes for a retained
 * open fid. NULL or unopened returns zero. The open fixes it. No I/O.
 * RU: Вернуть предел данных одного запроса в байтах для удерживаемого
 * открытого fid. Для NULL или неоткрытого fid вернуть ноль. Без I/O. */
size_t styxclientfidiounit(const StyxFid *fid);


/* EN/RU: Query current remote fid metadata;1/0, output changes only on success.
 * Tstat не открывает путь заново;1/0, output только при успехе. */
int styxclientstat(StyxFid *fid, StyxMeta *output);


/* EN/RU: Cancellable Topen/Tstat require mountfd and result; return1/0, count0.
 * Original replies win over cancellation. Sent unacknowledged Topen poisons the fid:
 * no later open/data replay; caller still owns it and may stat/clunk. Tstat leaves
 * output untouched on every failure and does not poison the fid. Serialize/pin fid.
 * NULL cancel keeps the normal deadline; non-NULL tokens remain single-use.
 * Отменяемые Topen/Tstat:1/0, count0, result обязателен; original reply приоритетен.
 * Topen без acknowledgement блокирует повторный open/data; Tstat не меняет output
 * при отказе и не poison fid. Caller удерживает/сериализует fid; token single-use. */
int styxclientopencancel(StyxFid *fid, int mode, StyxCancel *cancel, StyxTransfer *result);
int styxclientstatcancel(StyxFid *fid, StyxMeta *output, StyxCancel *cancel, StyxTransfer *result);


/* EN: Return nonzero to stop the caller's pending data transfer.
 * state is borrowed opaque data; keep the hook brief and keep it valid until return.
 * RU: Вернуть ненулевое значение для остановки ожидающей передачи. Колбэк
 * должен быстро завершаться, непрозрачное state сохраняется до возврата. */
typedef int (*StyxClientStop)(void *state);


/* EN: Read one native chunk. Sample optional stop(state) on the calling
 * thread before sending and during multiplexed reply waits. Keep fid and the
 * buffer valid through return. offset and size are bytes. Set result to the
 * acknowledged count or termination flags. When stop is set, cancelled reports
 * a hook-requested stop. Serial clients sample before sending only.
 * RU: Прочитать нативный фрагмент. Проверять необязательный stop(state) у
 * вызывающего до отправки и во время ожидания на мультиплексоре. Удерживать
 * fid и буфер до возврата. offset и size заданы в байтах. В result записать
 * подтверждённую длину или флаги завершения. Если задан stop, cancelled отмечает
 * остановку по колбэку. Последовательный клиент проверяет до отправки. */
void styxclientreaduntil(StyxFid *fid, unsigned long long offset, void *bytes, size_t size,
    StyxClientStop stop, void *state, StyxTransfer *result);


/* EN: Write one native chunk with the same stop protocol as readuntil.
 * Read size bytes from bytes at offset with the same result and ownership rules.
 * On cancellation after a write attempt, effects may be uncertain.
 * RU: Записать нативный фрагмент с отменой как у readuntil. После попытки
 * записи её эффекты при отмене могут остаться неизвестными. Прочитать size байтов
 * из bytes для записи со смещения offset по тем же правилам result и владения. */
void styxclientwriteuntil(StyxFid *fid, unsigned long long offset, const void *bytes, size_t size,
    StyxClientStop stop, void *state, StyxTransfer *result);


/* EN/RU: One actual Tread/Twrite chunk, signed64 offset range; exact confirmed
 * prefix, no auto retry. Uncertain effects poison further data calls, except a
 * new offset-zero read of an already-open read-only directory.
 * Один Tread/Twrite chunk; точный prefix, без retry. При uncertain effects
 * разрешён только новый Tread с нуля у каталога, открытого на чтение. */
void styxclientread(StyxFid *fid, unsigned long long offset, void *bytes, size_t size, StyxTransfer *result);
void styxclientwrite(StyxFid *fid, unsigned long long offset, const void *bytes, size_t size, StyxTransfer *result);


/* EN/RU: Cancellable chunk requires native PHY client; same precise-prefix contract.
 * Original acknowledgement before Rflush wins; otherwise cancelled is set, with
 * uncertain effects if original bytes were sent. Caller serializes the fid.
 * Cancellable chunk требует mountfd; original acknowledgement не теряется. */
void styxclientreadcancel(StyxFid *fid, unsigned long long offset, void *bytes, size_t size, StyxCancel *cancel, StyxTransfer *result);
void styxclientwritecancel(StyxFid *fid, unsigned long long offset, const void *bytes, size_t size, StyxCancel *cancel, StyxTransfer *result);


/* EN/RU: Immutable explicit-cancel capability,1 for carrier-owner,0 for NULL/legacy; no I/O.
 * Immutable explicit-cancel capability:1 carrier-owner,0 NULL/legacy; без I/O/прав. */
int styxclientcancellable(StyxClient *client);


/* EN/RU: Local capability snapshot;1 if live carrier owner has at least two RPC slots,0 otherwise.
 * Local capability snapshot;1 для live carrier owner минимум с двумя RPC slots. */
int styxclientwatchable(StyxClient *client);


/* EN/RU: Long-lived native read without ordinary request deadline; explicit token required.
 * Same precision/flush fences as readcancel. Heartbeat/terminal/cancel still operate.
 * Caller pins/serializes fid and token; requires watchable client, uses one RPC slot.
 * Долгий native read без обычного deadline; explicit token, heartbeat/cancel сохраняются. */
void styxclientreadwatch(StyxFid *, unsigned long long, void *, size_t, StyxCancel *, StyxTransfer *);


/* EN/RU: Decode one complete original stat record; bytes borrowed,1/0 and consumed.
 * Reject malformed/truncated records and unsafe basename, no partial output.
 * Разобрать одну полную stat-запись;1/0 и consumed, без unsafe basename. */
int styxclientrecord(const void *bytes, size_t size, StyxMeta *output, size_t *consumed);


/* EN/RU: Consume one fid, clunk if transport usable, then drop its connection pin.
 * Поглотить fid, clunk если transport пригоден; NULL допустим. */
void styxclientclunk(StyxFid *fid);

/* EN/RU: Consume owned fid always; cancellable Tclunk on carrier-owner, async cleanup on legacy.
 * An unacknowledged request schedules one independent best-effort cleanup; never reuses fid numbers.
 * The caller serializes access and transfers ownership of fid. On a paired watchable carrier,
 * a borrowed non-NULL token lets an admitted Tclunk wait for a reply or explicit cancellation.
 * Other requests retain the ordinary deadline. Use the token for one operation.
 * Поглотить fid всегда; carrier-owner Tclunk отменяем, legacy cleanup async; без Rclunk
 * выполняется одна отдельная попытка закрытия. Вызывающий упорядочивает доступ и передаёт fid.
 * На парном канале с watch и ненулевым token допущенный Tclunk ждёт ответ или явную отмену.
 * В остальных случаях действует обычный таймаут. Token заимствуется для одной операции. */
void styxclientclunkcancel(StyxFid *fid, StyxCancel *cancel);


/* EN/RU: Consume fid without RPC wait; native worker owns client/number only.
 * Setup failure fails the connection, never leaks caller ownership or waits for a guest.
 * Поглотить fid без RPC wait; worker владеет client/number; setup failure завершает connection. */
void styxclientclunklater(StyxFid *fid);


/* EN/RU: Borrow pinned fid; directory1/file0/invalid-1, no RPC.
 * Заимствовать pinned fid; directory1/file0/invalid-1, без RPC. */
int styxclientfiddirectory(StyxFid *fid);

/* EN: Borrow the locally resolved path of fid until clunk. NULL if unavailable.
 * No requests or identity changes. Keeps the path on the held fid.
 * RU: Заимствовать разрешённый локальный путь fid до clunk. NULL при отсутствии.
 * Без запросов и смены идентичности удерживаемого fid. */
const char *styxclientfidpath(const StyxFid *fid);

/* EN: Send one Tcreate on a caller-owned unopened directory fid. Acknowledged
 * success opens the child on the same fid. Uncertainty fences the fid against retry.
 * RU: Передать один Tcreate на неоткрытом fid каталога вызывающего. При успехе
 * тот же fid открывает потомка. Неопределённый исход запрещает повтор на этом fid. */
int styxclientcreate(StyxFid *directory, const char *name, unsigned permissions, int mode, StyxTransfer *result);

/* EN: Create one directory with the given 0777 permission mask. Success opens
 * it for reading on the same fid. Serialize use and retirement of that fid.
 * RU: Создать каталог с правами в пределах 0777 и открыть для чтения на том же fid.
 * Сериализовать использование и закрытие fid. */
int styxclientmkdir(StyxFid *directory, const char *name, unsigned permissions, StyxTransfer *result);


/* EN: Send one Tremove and always consume fid. result receives the acknowledgement.
 * RU: Передать один Tremove и поглотить fid при любом исходе. Подтверждение в result. */
int styxclientremove(StyxFid *fid, StyxTransfer *result);

/* EN: Like create, with one optional stop token on a multiplexed client.
 * On success the caller still owns the same fid, now open on the new file.
 * RU: Как create, с необязательным токеном остановки мультиплексного клиента.
 * При успехе тот же fid принадлежит вызывающему и открыт на новом файле. */
int styxclientcreatecancel(StyxFid *directory, const char *name, unsigned permissions, int mode,
    StyxCancel *cancel, StyxTransfer *result);


/* EN: Own a single-use token borrowing stop/state through the synchronous
 * operation. A multiplexed RPC can await a free tag within its deadline and
 * samples the optional hook outside client and mux locks while waiting.
 * Return NULL on allocation failure. Retire with styxcancelfree.
 * RU: Создать одноразовый токен, заимствующий stop/state на время синхронной
 * операции. Мультиплексный вызов может ждать свободный tag до своего срока.
 * Необязательный колбэк опрашивается вне замков клиента и мультиплексора.
 * При нехватке памяти вернуть NULL. Освобождать через styxcancelfree. */
StyxCancel *styxcancelcreatepoll(StyxClientStop stop, void *state);


/* EN: Like mkdir with an optional one-use token. Keep the owned directory
 * fid until cleanup and read result to distinguish acknowledgement from uncertainty.
 * RU: Как mkdir с необязательным одноразовым токеном. Удерживать собственный
 * fid каталога до закрытия и проверять result на подтверждение или неопределённость. */
int styxclientmkdircancel(StyxFid *directory, const char *name, unsigned permissions,
    StyxCancel *cancel, StyxTransfer *result);


/* EN: Report whether a borrowed, pinned fid uses multiplexed cancellation.
 * Return zero for NULL or a serial transport. No I/O.
 * RU: Проверить поддержку мультиплексной отмены у удерживаемого fid.
 * Для NULL и последовательного транспорта вернуть ноль. Без ввода-вывода. */
int styxclientfidcancellable(StyxFid *fid);


/* EN: Report the live watch capability on a borrowed, pinned fid without I/O.
 * RU: Проверить возможность длительного чтения удерживаемого fid без I/O. */
int styxclientfidwatchable(StyxFid *fid);


/* EN: Like remove, with one optional stop token. Always consumes fid, scheduling
 * cleanup when the original request was not acknowledged.
 * RU: Как remove, с необязательным токеном остановки. Всегда поглощает fid.
 * Без ответа на исходный запрос планирует отдельное освобождение fid. */
int styxclientremovecancel(StyxFid *fid, StyxCancel *cancel, StyxTransfer *result);

#ifdef __cplusplus
}
#endif
#endif
