/* Copyright (c) 2026 bhgv
 * EN: Private copied registry and timing state shared by input modules.
 * RU: Закрытые копии реестра и состояния времени для модулей ввода.
 */
#ifndef FVM_INPUT_GAME_INPUT_STORAGE_HPP
#define FVM_INPUT_GAME_INPUT_STORAGE_HPP /* Private include guard / Защита заголовка. */
#include "flashvm/game_input.h"

struct FVM_GameInputRegistry;

namespace fvm_game_input
{


struct Cache; /* Bounded optional sample ring / Необязательное кольцо выборок. */


/* EN: One physical connection; POD fields permit transactional compaction.
 * RU: Одно подключение; поля POD позволяют транзакционное уплотнение. */
struct Device
{
    bool readable; /* Host can sample this connection / Хост может опрашивать подключение. */
    bool requested; /* Guest enabled request / Запрос enabled гостя. */
    FVM_GameInputDeviceInfo info; /* Copied identity / Копия ID. */
    FVM_GameInputControlInfo controls[FVM_GAME_INPUT_MAX_CONTROLS]; /* Descriptors + values / Описания и значения. */
    bool dirty[FVM_GAME_INPUT_MAX_CONTROLS]; /* Changes since capture / Изменения после снимка. */
    bool pending[FVM_GAME_INPUT_MAX_CONTROLS]; /* Captured, not delivered / Снятые, ещё не доставлены. */
    unsigned long interval; /* Requested milliseconds, zero means frame / Интервал мс, ноль — кадр. */
    bool clock_seen; /* Last offer timestamp initialized / Есть время предложения. */
    double last_offer; /* Latest valid offer on monotonic host clock / Последнее предложение по часам хоста. */
    bool sample_seen; /* Positive interval has an anchor / Есть начало положительного интервала. */
    double last_sample; /* Timestamp of last accepted timed offer / Время принятой выборки. */
    bool raw_pending; /* Unsampled frame-mode offer / Ожидающее предложение кадра. */
    double raw[FVM_GAME_INPUT_MAX_CONTROLS]; /* Latest copied frame-mode values / Последние сырые значения. */
    Cache *cache; /* Owned ring or null; compaction transfers ownership / Кольцо либо null; перенос владения. */
};


/* EN: Check the owner context is usable outside GC and teardown.
 * RU: Проверить контекст владельца вне GC и удаления. */
bool usable(FVM_Context *context);


/* EN: Borrow one live token's native slot; invalidated by registry mutation.
 * RU: Заимствовать запись живого маркера; мутация реестра инвалидирует её. */
Device *find(FVM_GameInputRegistry *registry, FVM_GameInputHandle handle);


/* EN: Clear scheduling and control-change state for a connection transition,
 * keeping the monotonic offer clock, requested interval and accepted sample.
 * RU: Очистить расписание и отметки изменений при переходе подключения,
 * сохранив монотонные часы, интервал и принятую выборку. */
void reset_sampling(Device &device);


/* EN: Add one accepted sample to a configured enabled ring; no allocation.
 * RU: Добавить принятую выборку во включённое кольцо; без выделения. */
void cache_sample(Device &device);


/* EN: Destroy the optional ring; caller owns a live slot.
 * RU: Удалить необязательное кольцо; вызывающий владеет живой записью. */
void release_cache(Device &device);
}


/* EN: Bounded native storage, no GC edges and no borrowed host pointers.
 * RU: Ограниченное нативное хранилище, без ссылок GC и указателей хоста. */
struct FVM_GameInputRegistry
{
    bool available; /* Host declaration / Декларация хоста. */
    unsigned int count; /* Connected devices / Подключённые устройства. */
    FVM_GameInputHandle last; /* Monotonic token, even across disabling / Монотонный маркер. */
    fvm_game_input::Device devices[FVM_GAME_INPUT_MAX_DEVICES]; /* Compact connection order / Порядок подключения. */


    /* EN: Initialize only live state; slots are written before count increases.
     * RU: Инициализировать живое состояние; слоты записываются до роста count. */
    FVM_GameInputRegistry() : available(false), count(0), last(0)
    {
    }
};
#endif
