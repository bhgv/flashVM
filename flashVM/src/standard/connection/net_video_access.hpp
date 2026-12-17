/* Copyright (c) 2026 bhgv
 * [GC:] EN: Protect copied NetStream pixels according to the final response and the caller.
 * RU: Защищать копирование пикселей NetStream с учётом итогового ответа и вызывающего фильма.
 */
#ifndef FVM_NET_VIDEO_ACCESS_HPP
#define FVM_NET_VIDEO_ACCESS_HPP /* Private owner-side video access contract. */
#include "connections.hpp"

/* [GC:] EN: Retain the current producer and generation with its rooted bitmap.
 * A null source removes the provenance when a replacement is authored or captured locally.
 * RU: Привязать текущий поток и его поколение к удерживаемому изображению.
 * Нулевой source снимает запись при замене на авторский кадр или кадр локального захвата. */
void fvm_video_stamp(FVM_Object &bitmap, FVM_Object *source);


/* [GC:] EN: Record the trusted, final location and whether policy was checked for this play.
 * The owner has already validated the serial. Copy the counted URL until close or replay.
 * RU: Записать доверенный итоговый адрес и допуск политики этого запуска.
 * Владелец уже проверил serial. Скопировать URL до закрытия или нового запуска. */
FVM_Result fvm_video_response(FVM_Object &stream, const char *url, size_t size, bool granted);


/* [GC:] EN: Apply the guest's origin at each bitmap paint within a synchronous raster extraction.
 * RU: Проверять происхождение вызывающего фильма при чтении растров внутри синхронного захвата. */
class FVM_VideoReadScope
{
    FVM_Context *context_;                  /* Borrowed owner through scope exit. */
    FVM_VideoReadScope *previous_;          /* Restored after nested extraction. */
    fvm_connections::Origin caller_;       /* Copied lexical movie origin. */
    bool denied_;                          /* Paint encountered a private video surface. */

    FVM_VideoReadScope(const FVM_VideoReadScope &);             /* A scope has one owner. */
    FVM_VideoReadScope &operator=(const FVM_VideoReadScope &); /* It cannot be reassigned. */

  public:


    /* [GC:] EN: Use caller's native origin, or the active movie if caller is null.
     * RU: Использовать нативный источник caller либо текущий фильм при нулевом caller. */
    FVM_VideoReadScope(FVM_Context *context, FVM_Object *caller);


    /* EN: Restore the enclosing guest scope. / RU: Восстановить внешний контекст захвата. */
    ~FVM_VideoReadScope();


    /* EN: Test a borrowed bitmap at the point of sampling, recording denial.
     * RU: Проверить заимствованный растр в точке чтения, сохранив отказ. */
    bool allows(FVM_Object &bitmap);


    /* EN: Report whether the current extraction attempted a denied read.
     * RU: Сообщить о запрещённом чтении во время текущего захвата. */
    bool denied() const;
};
#endif
