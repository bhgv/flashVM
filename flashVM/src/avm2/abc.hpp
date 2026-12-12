/* Copyright (c) 2026 bhgv
 * EN: Locate counted tables in a borrowed AVM2 ABC image.
 * RU: Находить таблицы с длинами в заимствованном образе ABC для AVM2.
 */
#ifndef FVM_AVM2_ABC_HPP
#define FVM_AVM2_ABC_HPP
#include "flashvm/flashvm.h"


namespace FVM_ABC
{
enum Pool
{
    Integers,      /* Signed 32-bit constants. */
    Unsigned,      /* Unsigned 32-bit constants. */
    Doubles,       /* IEEE binary64 constants. */
    Strings,       /* Counted UTF-8 bytes. */
    Namespaces,    /* Kind and URI indices. */
    NamespaceSets, /* Lists of namespace indices. */
    Multinames,    /* Qualified and dynamic names. */
    PoolCount      /* Number of constant pools. */
};
}


/* EN: Position and encoded count of a constant pool with implicit entry zero.
 * RU: Положение и число записей пула с неявной нулевой записью. */
struct FVM_ABCPool
{
    size_t offset;       /* Offset of the first explicit constant. */
    unsigned long count; /* Encoded count; zero and one both mean no explicit entries. */
};


/* EN: Offsets from the beginning of the original ABC payload.
 * RU: Смещения от начала исходного блока ABC. */
struct FVM_ABCLayout
{
    FVM_ABCPool pool[FVM_ABC::PoolCount]; /* Constant pool positions. */
    size_t methods;                 /* First method_info record. */
    unsigned long class_count;      /* Number of class/instance pairs. */
    size_t instances;               /* First instance_info record. */
    size_t classes;                 /* First class_info record. */
    size_t scripts;                 /* First script_info record. */
    size_t bodies;                  /* First method_body_info record. */
    unsigned long method_count;     /* Number of method signatures. */
    unsigned long script_count;     /* Number of script records. */
    unsigned long body_count;       /* Number of method bodies. */
};


/* EN: Class records borrowing only the source image identified by the layout.
 * RU: Записи класса относятся к исходному образу, заданному layout. */
struct FVM_ABCInstance
{
    unsigned long name;          /* Name index of the class. */
    unsigned long base;          /* Name index of the superclass. */
    unsigned int flags;          /* Encoded flags including optional protected namespace. */
    unsigned long protected_ns;  /* Protected namespace index, or zero when absent. */
    unsigned long interfaces;    /* Number of declared interface names. */
    size_t interface_names;      /* Offset of the first interface name index. */
    unsigned long initializer;   /* Instance constructor method index. */
    unsigned long trait_count;   /* Number of instance traits. */
    size_t traits;               /* Offset of the first instance trait. */
};


/* EN: Read an instance at offset in data of size bytes. Advance only on success.
 * RU: Прочитать экземпляр по offset из data размера size. Сдвинуть offset при успехе. */
FVM_Result fvm_abc_read_instance(const unsigned char *data, size_t size, size_t &offset, FVM_ABCInstance &out);


/* EN: Class-side metadata paired with one instance record.
 * RU: Метаданные объекта класса, парные записи экземпляра. */
struct FVM_ABCClass
{
    unsigned long initializer; /* Class initializer method index. */
    unsigned long trait_count; /* Number of static traits. */
    size_t traits;             /* Offset of the first static trait. */
};


/* EN: Read a class record from data at offset. Advance only on success.
 * RU: Прочитать запись класса из data по offset. Сдвинуть offset при успехе. */
FVM_Result fvm_abc_read_class(const unsigned char *data, size_t size, size_t &offset, FVM_ABCClass &out);


/* EN: Borrow one validated method body; the ABC image owns the code bytes.
 * RU: Представление проверенного тела метода; код принадлежит образу ABC. */
struct FVM_ABCBody
{
    unsigned long method;           /* Index in method_info. */
    unsigned long max_stack;        /* Declared operand-stack depth. */
    unsigned long local_count;      /* Count of local registers, including the receiver. */
    unsigned long initial_scope;    /* Scope depth on entry. */
    unsigned long max_scope;        /* Declared total scope-stack depth. */
    const unsigned char *code;      /* Borrowed bytecode. */
    size_t exceptions;              /* Offset of the first exception descriptor. */
    unsigned long exception_count;  /* Number of protected code ranges. */
    unsigned long trait_count;      /* Number of activation members. */
    size_t traits;                  /* Offset of the first activation trait. */
    unsigned long code_size;        /* Count of bytecode bytes. */
};


/* EN: Read a script initializer or method body at a record offset. Start at
 * layout.scripts or layout.bodies and use the corresponding count. Advance the
 * offset and publish the result only on success. Use the same image as layout.
 * RU: Прочитать инициализатор скрипта или тело метода по смещению записи.
 * Начать с layout.scripts или layout.bodies и использовать соответствующее
 * число записей. Результат и смещение меняются только при успехе.
 * Образ должен совпадать с тем, из которого получен layout. */
FVM_Result fvm_abc_read_script(const unsigned char *data, size_t size, unsigned long methods,
                              size_t &offset, unsigned long &initializer, unsigned long *trait_count = 0,
                              size_t *trait_offset = 0);
FVM_Result fvm_abc_read_body(const unsigned char *data, size_t size, unsigned long methods,
                            size_t &offset, FVM_ABCBody &out);


/* EN: Follow a trait's static name and slot or method operands.
 * RU: Содержит статическое имя члена и операнды слота или метода. */
struct FVM_ABCTrait
{
    unsigned long name;        /* Static QName in this ABC. */
    unsigned int flags;        /* Kind nibble and trait attributes. */
    unsigned long id;          /* Slot ID or method dispatch ID. */
    unsigned long target;      /* Slot type or method/class index. */
    unsigned long value;       /* Encoded constant index, or zero for no default. */
    unsigned int value_kind;   /* Kind of explicit constant. */
};


/* EN: Read one trait at a checked offset from the same ABC, advancing on success.
 * RU: Прочитать член по смещению того же ABC, продвигая offset при успехе. */
FVM_Result fvm_abc_read_trait(const unsigned char *data, size_t size, size_t &offset, FVM_ABCTrait &out);


/* EN: Signature fields needed to identify a plain script initializer.
 * RU: Поля сигнатуры, необходимые для определения инициализатора скрипта. */
struct FVM_ABCMethod
{
    unsigned long parameters;  /* Number of formal parameters. */
    size_t parameter_types;    /* Offset of the first parameter type in the ABC. */
    unsigned long return_type; /* Constant-pool multiname index. */
    unsigned long name;        /* Optional diagnostic string index. */
    unsigned int flags;        /* Encoded method flags. */
    unsigned long optional;    /* Count of trailing default parameters. */
    size_t option_data;        /* First option_detail record, or zero. */
};


/* EN: Check whether count satisfies signature, including defaults and variadic flags.
 * RU: Проверить число аргументов count с учётом значений по умолчанию и вариативных флагов. */
bool fvm_abc_accepts_arguments(const FVM_ABCMethod &signature, size_t count);


/* EN: Read one method signature from the same image as layout.methods.
 * RU: Прочитать одну сигнатуру из образа, которому принадлежит layout.methods. */
FVM_Result fvm_abc_read_method(const unsigned char *data, size_t size, size_t &offset, FVM_ABCMethod &out);


/* EN: Read the 46.16 table layout within data and size, writing layout only
 * on success. No allocation, bytecode verification or runtime binding.
 * RU: Прочитать таблицы версии 46.16 в диапазоне data и size, записав layout
 * при успехе. Без выделения памяти, проверки инструкций и связывания. */
FVM_Result fvm_abc_read(const unsigned char *data, size_t size, FVM_ABCLayout &layout);

#endif
