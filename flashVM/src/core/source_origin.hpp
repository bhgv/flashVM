/* Copyright (c) 2026 bhgv
 * EN: Connect canonical SWF byte ranges to native source debugger identities.
 * RU: Связать диапазоны канонического SWF с идентификаторами отладчика.
 */
#ifndef FVM_SOURCE_ORIGIN_HPP
#define FVM_SOURCE_ORIGIN_HPP
#include "debug_origin.h"
#include "../details/vector.hpp"
#include "flashvm/value.h"
#include "flashvm/source_debug.h"

struct FVM_CrashState;


/* EN: Keep the canonical bytes and identity of a movie available during import.
 * RU: Удерживать канонические байты и идентификатор фильма на время импорта. */
class FVM_DebugMovie
{
    FVM_Context *context_;                          /* Owning VM thread, borrowed for the import. */
    const fvm_detail::vector<unsigned char> *bytes_; /* Canonical SWF used by the importer. */
    unsigned long image_;                          /* Action origin identity, zero without a DebugID. */
    bool imported_;                                /* Whether this scope holds a separate image reference. */

    FVM_DebugMovie(const FVM_DebugMovie &);            /* Unique import lease. */
    FVM_DebugMovie &operator=(const FVM_DebugMovie &); /* Unique import lease. */

  public:

    /* EN: Borrow the loaded movie when decoded is null. For a separate SWF
     * with a DebugID, keep its decoded storage or reuse an identical live image.
     * RU: Заимствовать загруженный SWF при нулевом decoded. Для отдельного SWF
     * с DebugID удержать его байты или повторно использовать тот же живой образ. */
    FVM_DebugMovie(FVM_Context *context, fvm_detail::vector<unsigned char> *decoded, bool has_debug_id);


    /* EN: End the import's lease. / RU: Завершить удержание образа импортом. */
    ~FVM_DebugMovie();


    /* EN: Borrow canonical bytes until destruction. / RU: Заимствовать канонические байты до уничтожения. */
    const fvm_detail::vector<unsigned char> &bytes() const
    {
        return *bytes_;
    }


    /* EN: Return the originating image's ID. / RU: Вернуть исходный идентификатор образа. */
    unsigned long image() const
    {
        return image_;
    }
};


/* EN: Reset the loaded image identity after replacing the context's SWF bytes.
 * Reuse the installed symbols' identity only when all canonical bytes match.
 * RU: При замене SWF контекста сбросить его идентификатор. Использовать
 * идентификатор загруженных символов только при полном совпадении байтов. */
void fvm_debug_movie_replaced(FVM_Context *context);


/* EN: Obtain the loaded SWF's identity from the context, assigning it lazily.
 * RU: Получить идентификатор загруженного SWF контекста, назначив при первом запросе. */
unsigned long fvm_debug_loaded_image(FVM_Context *context);


/* EN: Allocate one process-wide ID. Zero indicates exhausted identity space.
 * RU: Выдать идентификатор в пределах процесса. Ноль означает исчерпание идентификаторов. */
unsigned long fvm_debug_next_image();


/* EN: Compare the complete canonical bytes of two nonempty movies.
 * RU: Сравнить полные канонические байты двух непустых SWF. */
bool fvm_debug_same_movie(const fvm_detail::vector<unsigned char> &a, const fvm_detail::vector<unsigned char> &b);


/* EN: Return the live imported identity that exactly matches bytes in context.
 * RU: Найти живой импортированный образ контекста с теми же байтами. */
unsigned long fvm_debug_find_import(const FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes);


/* EN: Match an independently imported image with the context's already installed SWD.
 * RU: Сопоставить импортированный image с уже подключённым SWD контекста. */
void fvm_debug_match_import(FVM_Context *context, unsigned long image, const fvm_detail::vector<unsigned char> &bytes);


/* [GC:] EN: Associate a context-owned action string with its canonical range.
 * The weak annotation holds the imported image until the string is released.
 * RU: Привязать строку действий контекста к её диапазону. Слабая запись
 * удерживает импортированный образ до освобождения строки. */
void fvm_debug_remember_block(FVM_Context *context, const char *code, const FVM_DebugOrigin &origin);


/* [GC:] EN: Drop a weak annotation before the owner can reuse the string address.
 * RU: Удалить слабую запись адреса до его повторного использования. */
void fvm_debug_forget_block(FVM_Context *context, size_t address);


/* EN: Release remaining canonical import storage at context teardown.
 * RU: Освободить оставшиеся канонические образы при завершении контекста. */
void fvm_debug_destroy_imports(FVM_CrashState &state);


/* [GC:] EN: Read the origin of a retained action string on the owner thread.
 * A fresh, ordinary or deserialized string has an empty origin.
 * RU: Прочитать позицию сохранённой строки байткода в потоке владельца.
 * У новой, обычной или восстановленной из графа строки привязка пуста. */
FVM_DebugOrigin fvm_debug_block_origin(const FVM_Context *context, const FVM_Value &code);


/* EN: Report the first mapped source line in an exact retained action span.
 * RU: Найти первую строку исходника в точном диапазоне сохранённых действий. */
FVM_Result fvm_debug_block_source(const FVM_Context *context, const FVM_Value &code, FVM_DebugSourcePosition *out);


// EN: Add a companion map without replacing a map already used by the same image.
// RU: Добавить карту, сохранив установленную ранее для того же образа.
FVM_Result fvm_debug_add_swd(FVM_Context *, const void *, size_t, const void *, size_t);

#endif
