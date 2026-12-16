/* Copyright (c) 2026 bhgv
 * EN: Local reference operands and transparent AS bindings.
 * RU: Локальные ссылочные операнды и прозрачные привязки AS.
 */
#ifndef FVM_VARIABLE_REFS_HPP
#define FVM_VARIABLE_REFS_HPP
#include "flashvm/value.h"

struct FVM_AccessorEntry;


/* [GC:] EN: Convert a rooted value before publishing a typed local slot.
 * RU: Преобразовать удерживаемое значение перед записью типизированного локального слота. */
typedef FVM_Result (*FVM_RefConvert)(FVM_Context *, FVM_Value &);


/* [GC:] EN: Check a rooted value against ordinal in the declaration's local domain.
 * RU: Проверить удерживаемое значение по номеру ordinal в локальном домене объявления. */
typedef FVM_Result (*FVM_RefCheck)(FVM_Object &, unsigned long, FVM_Value &);


/* [GC:] EN: Validate a rooted write against a verified owner-local slot.
 * RU: Проверить удерживаемую запись по типу проверенного локального слота. */
struct FVM_RefConstraint
{
    FVM_RefCheck check;    /* Declaring VM's check. */
    FVM_Object *domain;    /* Managed owner of the verified declaration. */
    unsigned long ordinal; /* Declaring VM's slot ordinal. */
};


/* EN: Primitive slot type preserved with a captured index.
 * RU: Тип примитивного слота, сохранённый вместе с захваченным индексом. */
enum FVM_RefKind
{
    FVM_REF_ANY,     /* Unrestricted slot. */
    FVM_REF_BOOLEAN, /* AS3 Boolean. */
    FVM_REF_NUMBER,  /* AS3 Number. */
    FVM_REF_INT32,   /* AS3 int. */
    FVM_REF_UINT32,  /* AS3 uint. */
    FVM_REF_STRING   /* Nullable AS3 String. */
};


/* EN/RU: Is this a private reference operand? / Это внутренний ссылочный операнд? */
bool fvm_is_variable_ref(const FVM_Value *);


/* [GC:] EN: Borrow a rooted Ref's plain stored value for debugging without invoking accessors.
 * RU: Заимствовать простое значение удерживаемого Ref для отладки без вызова обработчиков. */
bool fvm_peek_variable_ref(const FVM_Value &ref, FVM_Value *out);


/* [GC:] EN: Read or replace the captured value in the owner context. A remote
 * reference uses its existing cell lease. Both calls keep ref rooted.
 * RU: Прочитать или заменить захваченное значение у владельца. Удалённая
 * ссылка использует существующую аренду ячейки. Оба вызова удерживают ref. */
FVM_Result fvm_variable_ref_get(FVM_Context *context, FVM_Object *ref, FVM_Value *out);
FVM_Result fvm_variable_ref_set(FVM_Context *context, FVM_Object *ref, const FVM_Value *value);


/* EN/RU: Bind a new name to a reference operand. / Привязать новое имя к ссылке. */
FVM_Result fvm_bind_variable_ref(FVM_Context *, FVM_Object *, const char *, size_t, const FVM_Value *);


/* EN: Assign a borrowed value to an unqualified AS binding. A received reference
 * detaches locally. Value and owner are rooted by the evaluator.
 * RU: Присвоить заимствованное значение имени AS. Принятая ссылка отвязывается
 * локально. Значение и владелец защищены корнями вычислителя. */
FVM_Result fvm_assign_variable_binding(FVM_Context *, FVM_Object *, const char *, size_t, const FVM_Value *);


/* [GC:] EN: Borrow the captured operand of an actual transparent alias.
 * RU: Заимствовать захваченный операнд настоящей прозрачной привязки. */
FVM_Object *fvm_variable_ref_accessor(const FVM_AccessorEntry &entry);


/* EN: If ref targets a raw numeric index, return a borrowed pointer to that index.
 * RU: Если ref указывает на нативный числовой слот, вернуть заимствованный указатель на индекс. */
const unsigned long *fvm_variable_ref_index(const FVM_Object *ref);


/* [GC:] EN: Wrap a raw index that the declaring VM has already authorized.
 * RU: Обернуть нативный индекс, доступ к которому уже проверила объявившая VM. */
FVM_Result fvm_capture_index_ref(FVM_Context *context, FVM_Object *owner, unsigned long index, FVM_Value *out,
                                 FVM_RefConvert convert = NULL, FVM_RefKind kind = FVM_REF_ANY,
                                 const FVM_RefConstraint *constraint = NULL);


/* [GC:] EN: Borrow the declaring domain of an owner-local constraint, if any.
 * RU: Заимствовать домен объявления локального ограничения, если оно установлено. */
FVM_Object *fvm_variable_ref_domain(const FVM_Object *ref);


/* [GC:] EN: Borrow ref's class slot constraint or return null for an ordinary Ref.
 * RU: Заимствовать ограничение классового слота ref либо вернуть null для обычного Ref. */
const FVM_RefConstraint *fvm_variable_ref_constraint(const FVM_Object *ref);


/* EN: Read ref's primitive slot type, if it was captured by the declaring VM.
 * RU: Прочитать тип примитивного слота ref, сохранённый объявившей VM. */
FVM_RefKind fvm_variable_ref_kind(const FVM_Object *ref);


/* EN: Return ref's optional local slot coercion. Its function pointer owns no context state.
 * RU: Вернуть необязательное локальное приведение ref. Функция не хранит состояние контекста. */
FVM_RefConvert fvm_variable_ref_conversion(const FVM_Object *ref);


/* [GC:] EN: Capture an existing own slot of args[0]. Resolve the evaluated key in args[1]
 * as a native numeric index or a named property. With one argument, root it in
 * a private slot. Transfer the reference operand into out.
 * RU: Захватить собственный слот args[0], разрешив вычисленный ключ args[1] как числовой
 * индекс нативной таблицы или имя свойства. Один аргумент удержать
 * в приватном слоте. Вернуть ссылочный операнд в out. */
extern "C" FVM_Result fvm_capture_variable_ref(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


#endif
