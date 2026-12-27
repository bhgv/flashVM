/* Copyright (c) 2026 bhgv
 * EN: Bind the Player 9 Socket class to the existing binary codec and TCP worker.
 * RU: Связать Socket Player 9 с существующим двоичным кодеком и рабочим потоком TCP.
 */
#ifndef FVM_AVM2_SOCKET_HPP
#define FVM_AVM2_SOCKET_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Activation;

/* [GC:] EN: Construct a Socket or dispatch one member on its rooted receiver.
 * RU: Создать Socket либо выполнить метод на удерживаемом получателе. */
class SocketOperation
{
    Activation &frame_; /* Rooted operands and call budget of the current AS3 frame. */

    /* [GC:] EN: Normalize host and port, then queue a policy-checked attempt.
     * RU: Нормализовать host и port, затем поставить проверенную попытку в очередь. */
    FVM_Result connect(FVM_Object &, const FVM_Value &, const FVM_Value &);

  public:
    /* EN: Borrow frame. / RU: Заимствовать кадр frame. */
    explicit SocketOperation(Activation &frame) : frame_(frame) {}

    /* EN: Initialize buffers and an optional connection. / RU: Создать буферы и при необходимости соединение. */
    FVM_Result construct(size_t, const FVM_Value *, FVM_Value &);

    /* EN: Run a verified Socket operation with rooted args. / RU: Выполнить операцию Socket с удерживаемыми args. */
    FVM_Result call(FVM_Object &, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);
};

/* EN: Choose bytesPending admission from the calling movie, or the Socket
 * declaration outside a guest frame. Borrow initialized socket on its owner.
 * RU: Допуск bytesPending по вызывающему фильму либо объявлению Socket вне
 * кадра гостя. Заимствовать инициализированный socket во владельце. */
bool socket_pending_admitted(FVM_Object &socket);


/* EN: Recognize a declared Socket trait without a getter, network or allocation.
 * Borrow initialized socket and counted name in the owner thread.
 * RU: Распознать объявленный член Socket без геттера, сети и выделений.
 * Заимствовать socket и name известной длины в потоке владельца. */
bool socket_member(FVM_Object &socket, const FVM_Value &name);


/* EN: Read or write Socket state on the owner and report a native member's arity.
 * RU: Прочитать или изменить состояние Socket и вернуть арность нативного члена. */
FVM_Result read_socket(FVM_Object &, const FVM_Value &, FVM_Value &);
FVM_Result write_socket(FVM_Object &, const FVM_Value &, const FVM_Value &);
size_t socket_arity(const FVM_Value &);
}
#endif
