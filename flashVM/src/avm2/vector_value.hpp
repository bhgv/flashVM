/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-local typed Vector storage and shared AVM2 operations.
 * RU: Типизированное хранилище Vector и общие операции AVM2 владельца.
 */
#ifndef FVM_AVM2_VECTOR_VALUE_HPP
#define FVM_AVM2_VECTOR_VALUE_HPP
#include "vector_types.hpp"
#include "../gc/common/value_buffer.hpp"
#include "flashvm/avm2_api_profile.h"

struct FVM_GCVisitor; /* Visitor common to all collectors. */

namespace fvm_avm2
{
class Activation; /* Rooted call frame. */
class Script; /* Current domain and work budget. */


/* [GC:] EN: Authoritative Vector elements and its specialization.
 * RU: Хранить значения Vector и тип специализации. */
struct VectorValue
{
    FVM_GCValueBuffer elements; /* Packed elements with a separate tracing projection. */
    Type type;                  /* Exact specialization, not the element coercion type. */
    bool fixed;                 /* True when length-changing operations are prohibited. */


    /* EN: Make an empty variable-length vector of specialization kind.
     * RU: Создать пустой Vector специализации kind с изменяемой длиной. */
    explicit VectorValue(Type kind) : type(kind), fixed(false)
    {
    }
};


/* EN: Borrow the local Vector resource of value, or null.
 * RU: Заимствовать локальный ресурс Vector значения value либо null. */
VectorValue *vector_value(FVM_Context *context, const FVM_Value &value);


/* EN: Allocate initialized elements after the caller has checked and charged the size.
 * RU: Выделить и заполнить элементы после проверки и учёта размера вызывающим кодом. */
FVM_Result new_vector(FVM_Context *context, Type type, size_t length, bool fixed, FVM_Value &out);


/* [GC:] EN: Report the number of dense entries and visit their strong edges.
 * RU: Вернуть число плотных записей и обойти их сильные ссылки. */
size_t vector_edges(const FVM_Object *object, bool versions);


/* [GC:] EN: Check whether object has the audited, context-independent vector destructor.
 * RU: Убедиться, что object использует проверенный деструктор без доступа к контексту. */
bool vector_leaf_release(const FVM_Object &object);
void visit_vector(const FVM_Object *object, const FVM_GCVisitor &visitor);


/* EN: Apply a supported element class token to the Vector factory.
 * RU: Применить поддерживаемый маркер типа к фабрике Vector. */
FVM_Result apply_vector_type(Script &script, const FVM_Value &factory, size_t count,
                             const FVM_Value *args, FVM_Value &out);


/* EN: Read a public member/key; signal index faults, or NOT_FOUND for methods.
 * RU: Прочитать открытый член/индекс либо вернуть ошибку границ или NOT_FOUND. */
FVM_Result read_vector(FVM_Context *context, const VectorValue &vector, const FVM_Value &key, FVM_Value &out);


/* EN: Recognize a canonical index name independently of the current length.
 * RU: Распознать каноническое имя индекса независимо от текущей длины. */
bool vector_index_name(const FVM_Value &key);


/* EN: Test a member without reading a value; find the declared method arity.
 * RU: Проверить наличие члена без чтения; найти объявленную арность метода. */
bool has_vector_member(const VectorValue &vector, const FVM_Value &key, FVM_AVM2ApiProfile level);
size_t vector_arity(const FVM_Value &key, FVM_AVM2ApiProfile level);


/* EN: Find a sequence method by its public name.
 * RU: Найти метод последовательности по открытому имени. */
size_t vector_sequence_arity(const FVM_Value &key);


/* EN: Resolve a possibly negative Number within a sequence of the given length.
 * RU: Ограничить смещение типа Number с учётом отсчёта от конца при отрицательном значении. */
size_t vector_clamp(double offset, size_t length);


/* EN: Return the callback method arity for key or the no-method sentinel.
 * RU: Вернуть арность метода с обработчиком для key либо признак отсутствия метода. */
size_t vector_callback_arity(const FVM_Value &key);


class VectorOperation
{
    Activation &frame_; /* Borrowed frame containing rooted receiver and operands. */


    /* [GC:] EN: Coerce and retain one element before changing the receiver.
     * RU: Привести и удержать один элемент до изменения получателя. */
    FVM_Result element(Type type, FVM_Value &value);

  public:


    /* EN: Borrow frame for one native operation.
     * RU: Заимствовать кадр для одной нативной операции. */
    explicit VectorOperation(Activation &frame) : frame_(frame)
    {
    }


    /* EN: Construct a bounded dense Vector or assign one property.
     * RU: Создать ограниченный плотный Vector либо записать свойство. */
    FVM_Result construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);
    FVM_Result write(VectorValue &vector, const FVM_Value &key, const FVM_Value &value);


    /* EN: Call a specialized class as a conversion function.
     * RU: Вызвать специализированный класс как функцию преобразования. */
    FVM_Result convert(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Execute sequence operations using the original rooted receiver.
     * RU: Выполнить операции над последовательностью с исходным удерживаемым получателем. */
    FVM_Result sequence(const FVM_Value &receiver, VectorValue &vector, const FVM_Value &key,
                        size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Invoke a rooted callback and return the method-specific result or its failure.
     * RU: Вызвать удерживаемый обработчик и вернуть результат метода либо ошибку. */
    FVM_Result callbacks(const FVM_Value &receiver, VectorValue &vector, const FVM_Value &key,
                         size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Replace a range in vector using rooted args and return the removed elements.
     * RU: Заменить диапазон в vector с удержанием args и вернуть удалённые элементы. */
    FVM_Result splice(VectorValue &vector, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Insert or remove one FP19 element on a rooted receiver.
     * RU: Вставить или удалить один элемент FP19 на удерживаемом получателе. */
    FVM_Result edit(VectorValue &vector, bool insert, size_t count, const FVM_Value *args, FVM_Value &out);


    /* EN: Insert or remove elements at either end of the sequence.
     * RU: Добавить или удалить элементы с любого конца последовательности. */
    FVM_Result method(VectorValue &vector, const FVM_Value &key, size_t count,
                      const FVM_Value *args, FVM_Value &out);
};
}
#endif
