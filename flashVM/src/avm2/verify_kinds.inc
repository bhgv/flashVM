/* Copyright (c) 2026 bhgv
 * EN: Define the verifier's scalar, scope and typed instance lattice.
 * RU: Определить решётку скаляров, областей и типизированных экземпляров верификатора.
 */


/* EN: One conservative union of possible value kinds.
 * RU: Консервативное объединение возможных видов значения. */
typedef uint64_t KindMask; /* Possible kinds in an abstract verifier register. */


/* EN: Track which values may support a fixed slot.
 * RU: Учитывать, у каких значений возможен фиксированный слот. */
enum Kind
{
    UndefinedKind = 1U, /* Uninitialized or explicit undefined. */
    NullKind = 2U,      /* Null reference. */
    BooleanKind = 4U,   /* Boolean primitive. */
    NumberKind = 8U,    /* Number or UInt primitive. */
    StringKind = 16U,   /* Counted string primitive. */
    ObjectKind = 32U,   /* Object, function or class value. */
    ReceiverKind = 64U, /* Entry receiver whose class or script layout is known. */
    ActivationKind = 128U, /* Activation with the current method's exact trait table. */
    CatchKind = 256U, /* Named catch scope containing its single slot. */
    SlotlessKind = 512U, /* Native value without ABC fixed slots. */
    SignedIntKind = 1024U, /* ABC int, represented at runtime as a numeric word. */
    ScalarKinds = UndefinedKind | NullKind | BooleanKind | NumberKind | StringKind | SignedIntKind, /* No fixed slots. */
    UnknownKind = ScalarKinds | ObjectKind /* Value whose layout needs a runtime check. */
};


/* EN: Assign available upper mask bits to verified instance layouts within this method.
 * When those bits fill, preserve soundness with the unknown-object kind.
 * RU: Назначить старшие биты маски проверенным схемам экземпляров метода.
 * При исчерпании битов сохранить неизвестный вид объекта. */
class InstanceKinds
{
    static const unsigned first_ = 11U; /* Low bits are the fixed kinds above. */
    static const size_t capacity_ = sizeof(KindMask) * 8U - first_; /* Remaining layout bits. */
    const FVM_AVM2Movie &movie_;       /* Verified class definitions of this method. */
    size_t classes_[capacity_];        /* Populated class IDs parallel to allocated bits. */
    bool tokens_[capacity_];           /* True for a class object, false for an instance layout. */
    size_t count_;                     /* Number of allocated layout bits. */

  public:


    /* EN: Prepare empty per-method layout bindings. RU: Подготовить пустые связи метода. */
    explicit InstanceKinds(const FVM_AVM2Movie &movie) : movie_(movie), count_(0)
    {
    }


    /* EN: Encode a class token or its instance layout. Interfaces and overflow stay conservative.
     * RU: Закодировать объект класса или схему экземпляра. Для интерфейсов и переполнения оставить общий вид. */
    KindMask encode(size_t klass, bool token = false)
    {
        if (klass >= movie_.classes.size() || movie_.classes[klass].interface_type)
        {
            return ObjectKind;
        }
        size_t at = 0;
        while (at < count_ && (classes_[at] != klass || tokens_[at] != token))
        {
            ++at;
        }
        if (at == count_)
        {
            if (count_ == capacity_)
            {
                return ObjectKind;
            }
            classes_[count_] = klass;
            tokens_[count_++] = token;
        }
        return KindMask(1) << (at + first_);
    }


    /* EN: Extract the next class and token flag, consuming its bit and advancing the cursor.
     * RU: Получить следующий класс и признак объекта класса, сняв бит и продвинув курсор. */
    bool next(KindMask &mask, size_t &cursor, size_t &klass, bool &token) const
    {
        if (!(mask >> first_))
        {
            return false;
        }
        for (; cursor < count_; ++cursor)
        {
            const KindMask bit = KindMask(1) << (cursor + first_);
            if (mask & bit)
            {
                mask &= ~bit;
                klass = classes_[cursor];
                token = tokens_[cursor++];
                return true;
            }
        }
        return false;
    }
};


/* EN: Infer a constructed instance only from known class tokens. Other callable values stay unknown.
 * RU: Вывести схему экземпляра из известных объектов классов. Для прочих функций сохранить общий вид. */
KindMask constructed(KindMask receiver, InstanceKinds &instances)
{
    if (receiver & (ObjectKind | ReceiverKind))
    {
        return UnknownKind;
    }
    KindMask result = 0;
    size_t cursor = 0, klass;
    bool token;
    while (instances.next(receiver, cursor, klass, token))
    {
        if (token)
        {
            result |= instances.encode(klass);
        }
    }
    return result ? result : static_cast<KindMask>(UnknownKind);
}


/* EN: Map a verified declared parameter, coercion or catch type to its possible kinds.
 * RU: Отобразить проверенный тип параметра, приведения или обработчика в набор видов. */
KindMask declared(Type type, size_t klass, InstanceKinds &instances)
{
    if (type == ApplicationClassType)
    {
        return ObjectKind | NullKind;
    }
    if (klass != FVM_AVM2_NO_CLASS)
    {
        return instances.encode(klass) | NullKind;
    }
    switch (type)
    {
    case IntType:
        return SignedIntKind;
    case UIntType:
    case NumberType:
        return NumberKind;
    case BooleanType:
        return BooleanKind;
    case StringType:
        return StringKind | NullKind;
    case ObjectType:
    case AnyType:
        return UnknownKind;
    case VoidType:
        return UndefinedKind;
    default:
        return ObjectKind | NullKind;
    }
}


/* EN: Return the kinds guaranteed by op. Unknown operations keep a conservative mask.
 * RU: Вернуть виды, гарантированные op. Неизвестные операции сохраняют общий набор. */
KindMask produced(const FVM_AVM2Movie &movie, const Instruction &op, InstanceKinds &instances)
{
    switch (op.opcode)
    {
    case PushNull: return NullKind;
    case PushUndefined: return UndefinedKind;
    case PushTrue:
    case PushFalse:
    case ConvertBoolean:
    case CoerceBoolean:
    case Equals:
    case StrictEquals:
    case LessThan:
    case LessEqual:
    case GreaterThan:
    case GreaterEqual:
    case Not:
    case In:
    case HasNext2:
    case InstanceOf:
    case IsType:
    case IsTypeLate: return BooleanKind;
    case LoadInt8:
    case LoadInt16:
    case LoadInt32:
    case SignExtend1:
    case SignExtend8:
    case SignExtend16:
    case PushByte:
    case PushShort:
    case PushInt:
    case ConvertInt:
    case CoerceInt:
    case NegateInt:
    case IncrementInt:
    case DecrementInt:
    case BitNot:
    case AddInt:
    case SubtractInt:
    case MultiplyInt:
    case ShiftLeft:
    case ShiftRight:
    case BitAnd:
    case BitOr:
    case BitXor:
    case HasNext: return SignedIntKind;
    case LoadFloat32:
    case LoadFloat64:
    case PushUInt:
    case PushDouble:
    case PushNaN:
    case ConvertUInt:
    case ConvertNumber:
    case CoerceUInt:
    case CoerceNumber:
    case Negate:
    case Increment:
    case Decrement:
    case Subtract:
    case Multiply:
    case Divide:
    case Modulo:
    case ShiftUnsigned: return NumberKind;
    case Add: return NumberKind | SignedIntKind | StringKind | ObjectKind;
    case PushString:
    case TypeOf:
    case ConvertString:
    case EscapeXmlElement:
    case EscapeXmlAttribute: return StringKind;
    case CoerceString: return StringKind | NullKind;
    case CheckFilter:    /* A successful filter guard leaves an XML or XMLList value. */
    case NewObject:
    case NewArray:
    case NewFunction:
    case ApplyType:
    case PushNamespace: return SlotlessKind;
    case NewCatch: return movie.handlers[op.index].slot == FVM_AVM2_NO_SLOT ? SlotlessKind : CatchKind;
    case NewClass: return instances.encode(op.index, true);
    case GetGlobalScope: return ObjectKind;
    case NewActivation: return ActivationKind;
    case CallStatic: return declared(movie.methods[op.index].result, movie.methods[op.index].result_class, instances);
    case Coerce:
    case AsType: return declared(static_cast<Type>(op.index), op.arguments, instances);
    default: return UnknownKind;
    }
}
