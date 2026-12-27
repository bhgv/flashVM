/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver owner-service notifications as typed AS3 events.
 * RU: Доставлять уведомления служб владельца как типизированные события AS3.
 */
#ifndef FVM_AVM2_SERVICE_EVENTS_HPP
#define FVM_AVM2_SERVICE_EVENTS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Lend the current frame limits to a synchronous notification from a bare native service.
 * RU: Передать ограничения текущего кадра синхронному уведомлению нативной службы. */
class ServiceEventFrame
{
    FVM_Context *context_;              /* Borrowed owner until this service returns. */
    const ServiceEventFrame *previous_; /* Restored after nested dispatch. */
    ServiceEventFrame(const ServiceEventFrame &);
    ServiceEventFrame &operator=(const ServiceEventFrame &);

  public:
    const size_t available;  /* Remaining byte budget shared with the caller. */
    const unsigned int depth; /* Next active AS3 call depth. */


    /* EN: Publish the caller's bytes and nesting for this service's synchronous events.
     * RU: Передать лимит байтов и вложенность вызывающего для синхронных событий службы. */
    ServiceEventFrame(FVM_Context *context, size_t bytes, unsigned int next_depth);


    /* EN: Restore the preceding frame on every exit. / RU: Восстановить предыдущий кадр при любом выходе. */
    ~ServiceEventFrame();
};


/* [GC:] EN: Deliver a nonbubbling event of klass and type to rooted target on its
 * owner. first, second and third are optional, rooted subclass constructor payloads.
 * final_data, when supplied, reads the final typed data field after dispatch.
 * RU: Доставить невсплывающее событие klass с типом type удерживаемой цели
 * в её потоке. first, second и third — необязательные удерживаемые аргументы подкласса.
 * final_data при наличии получает поле data после доставки. */
FVM_Result service_event(FVM_Object &target, GlobalNative klass, const char *type,
                        const FVM_Value *first = 0, const FVM_Value *second = 0, FVM_Value *final_data = 0,
                        const FVM_Value *third = 0);
}
#endif
