/* Copyright (c) 2026 bhgv
 * EN: Shared host request and metadata state for the Flash Player 8 file classes.
 * RU: Состояние запросов и метаданных файловых классов Flash Player 8.
 */
#ifndef FVM_FILE_REFERENCE_STATE_HPP
#define FVM_FILE_REFERENCE_STATE_HPP /* Private chooser and transfer boundary. */
#include "host_services.hpp"

namespace fvm_file
{
extern const char LoadedDataKey[]; /* [GC:] Managed AVM2 ByteArray metadata slot. / Управляемое поле ByteArray AVM2. */


/* EN: Store request identities and the binding that chose the active file.
 * RU: Хранить номера запросов и поколение хоста, выдавшего выбранный файл. */
struct State
{
    unsigned long serial;     /* Current pending operation, zero when idle. */
    unsigned long generation; /* Host generation owning the file and request. */
    unsigned long selection;  /* Opaque user-approved file token. */
    unsigned int operation;   /* Pending browse, upload or download. */
    bool selected;            /* The pending download already delivered onSelect. */
    bool opened;              /* The transfer already delivered onOpen. */
    size_t received;          /* Greatest observed progress count. */
    size_t save_total;        /* Accepted SAVE size. / Принятый размер SAVE. */
    unsigned long save_request; /* Borrow window serial. / Serial заимствования. */
    const unsigned char *save_data; /* Temporary snapshot bytes. / Временный снимок. */
    size_t save_count;        /* Temporary snapshot length. / Длина снимка. */

    /* EN: Start without a file or pending request. / RU: Начать без файла и запроса. */
    State() : serial(0), generation(0), selection(0), operation(0), selected(false), opened(false), received(0),
              save_total(0), save_request(0), save_data(0), save_count(0)
    {
    }
};


/* EN: Read private state for a receiver with the given native kind.
 * RU: Прочитать состояние получателя указанного нативного класса. */
State *state(FVM_Context *, FVM_Object *, int kind = FVM_RESOURCE_FILE_REFERENCE);


/* EN: Read copied metadata, never run a script getter. All arguments are borrowed;
 * out receives the managed value or undefined, and an invalid receiver returns NOT_FOUND.
 * RU: Прочитать скопированные метаданные без getter скрипта. Аргументы заимствованы;
 * out получает управляемое значение или undefined, неверный получатель — NOT_FOUND. */
FVM_Result metadata(FVM_Context *context, FVM_Object *self, const char *key, FVM_Value &out);


/* [GC:] EN: Allocate one instance with its native state, broadcaster and private slots.
 * RU: Создать экземпляр с нативным состоянием, слушателями и скрытыми полями. */
FVM_Result construct(FVM_Context *, FVM_Object *klass, int kind, FVM_Object **instance);


/* [GC:] EN: Construct a FileReference from its native class capture after host approval.
 * RU: Создать FileReference из захвата нативного класса после согласия хоста. */
FVM_Result construct_reference(FVM_Context *, FVM_Object *capture, FVM_Object **instance);


/* [GC:] EN: Invoke the explicitly installed host through a synchronous request guard.
 * RU: Вызвать назначенный обработчик хоста с защитой синхронного запроса. */
FVM_Result host_request(FVM_Context *, FVM_Object *, const FVM_AVM1FileRequest &);


/* [GC:] EN: Issue a new serial, accept the request and initialize the pending state.
 * Optional save_data/save_count borrow the caller's snapshot only during SAVE.
 * RU: Выдать номер, принять запрос и настроить состояние ожидания.
 * Необязательные save_data/save_count заимствуют снимок только во время SAVE. */
FVM_Result queue(FVM_Context *, FVM_Object *, State &, FVM_AVM1FileRequest &, FVM_Value *out,
    const unsigned char *save_data = 0, size_t save_count = 0);


/* [GC:] EN: Deliver an event to the receiver's listener list using count numeric arguments.
 * RU: Передать событие слушателям получателя с count числовыми аргументами. */
FVM_Result notify(FVM_Context *, FVM_Object *, const char *event,
    unsigned int count, double a = 0, double b = 0);


/* EN: Reject paths in a basename supplied by the script or chooser.
 * RU: Отклонить путь в имени файла, полученном от скрипта или диалога. */
bool basename(const char *text);


/* [GC:] EN: Copy a checked host selection into one FileReference's private metadata and state.
 * RU: Скопировать проверенное описание выбранного файла в скрытое состояние FileReference. */
FVM_Result apply_selection(FVM_Context *, FVM_Object *, State &, const FVM_AVM1FileSelection &);

}
#endif
