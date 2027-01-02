/* Copyright (c) 2027 bhgv
 * EN: Private OCCT shape storage and owner-local stack admission.
 * RU: Закрытое хранилище фигур OCCT и допуск локального стека.
 */
#ifndef FVM_CAD_STATE_HPP
#define FVM_CAD_STATE_HPP
#include "flashvm/native_module.h"
#include <TopoDS_Shape.hxx>
#include <Standard_Failure.hxx>
#include <gp_Pnt.hxx>
#include <cmath>
#include <map>
#include <new>
#include <string>
#include <vector>

namespace fvm_cad
{
const size_t ShapeLimit = 128; /* Live handles per open / Handle на открытие. */
const size_t TopologyLimit = 50000; /* Unique subshapes / Уникальные подфигуры. */
const size_t PointLimit = 512; /* Input points / Входные точки. */
const double CoordinateLimit = 1e6; /* Model units / Единицы модели. */


/* EN: One session owns exact BRep shapes. RU: Сеанс владеет точными фигурами BRep. */
struct State
{
    std::string nonce; /* Per-open opaque prefix / Префикс открытия. */
    unsigned long serial; /* Monotonic within session / Счётчик сеанса. */
    std::map<std::string,TopoDS_Shape> shapes; /* Private exact shapes / Точные фигуры. */
};


/* EN: Validate callback operands using the negotiated C ABI.
 * RU: Проверить аргументы callback через согласованный C ABI. */
class Call
{
  public:
    FVM_Stack *stack; /* Borrowed rooted stack / Удерживаемый стек. */
    const FVM_NativeApiV1 &api; /* Host table / Таблица хоста. */
    State &state; /* Open state / Состояние открытия. */


    /* EN: Borrow the stack and state. RU: Заимствовать стек и состояние. */
    Call(FVM_Stack *s,const FVM_NativeModuleCallV2 *call)
        : stack(s),api(call->api->v2.v1),state(*static_cast<State *>(call->state)) {}


    /* EN: Number of input values. RU: Число входных значений. */
    unsigned int count() const
    {
        return api.stack_size(stack);
    }


    /* EN: Require finite numeric coordinate in the admitted model range.
     * RU: Потребовать конечное число в допустимом диапазоне модели. */
    bool number(int index,double &out) const
    {
        return api.stack_checknumber(stack,index,&out)==FVM_OK && std::isfinite(out) &&
            std::abs(out)<=CoordinateLimit;
    }


    /* EN: Read a strict Boolean flag represented by 0 or 1.
     * RU: Прочитать строгий числовой флаг 0 или 1. */
    bool flag(int index,bool &out) const
    {
        double n=0;
        if (!number(index,n) || (n!=0 && n!=1))
        {
            return false;
        }
        out=n!=0;
        return true;
    }


    /* EN: Read bounded counted text without embedding NUL.
     * RU: Прочитать ограниченный текст с длиной без встроенного нуля. */
    bool text(int index,size_t limit,std::string &out) const;


    /* EN: Resolve an opaque handle only in this open session.
     * RU: Разрешить непрозрачный handle только данного сеанса. */
    const TopoDS_Shape *shape(int index) const;


    /* EN: Parse whitespace-separated XYZ triples. RU: Разобрать тройки XYZ. */
    bool points(int index,std::vector<gp_Pnt> &out) const;


    /* EN: Validate and publish a new shape transactionally.
     * RU: Проверить и выдать новую фигуру транзакционно. */
    int publish(const TopoDS_Shape &shape);


    /* EN: Push a Number result. RU: Поместить числовой результат. */
    int numeric(double n) const
    {
        const FVM_Result ready=api.stack_pushnumber(stack,n);
        return ready==FVM_OK ? 1 : ready;
    }


    /* EN: Push counted UTF-8. RU: Поместить строку UTF-8 с длиной. */
    int string(const std::string &s) const
    {
        const FVM_Result ready=api.stack_pushstring_bytes(stack,s.data(),s.size());
        return ready==FVM_OK ? 1 : ready;
    }
};


/* EN: Convert kernel and allocation exceptions to the existing C status.
 * RU: Преобразовать исключения ядра и выделения памяти в статус C. */
template<int (*Operation)(Call &)>
int guarded(FVM_Context *context,FVM_Stack *stack,const FVM_NativeModuleCallV2 *native)
{
    if (!native || !native->api || !native->state || native->api->v2.v1.stack_context(stack)!=context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        Call call(stack,native);
        return Operation(call);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (const Standard_Failure &)
    {
        return FVM_ERROR;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}

FVM_Result start(void *userdata,void **state); /* Allocate / Создать. */
void stop(void *state); /* Release / Освободить. */
int drop(Call &call); /* Release one / Освободить один. */
int clear(Call &call); /* Release all / Освободить все. */
}
#endif
