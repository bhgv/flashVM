/* Copyright (c) 2026 bhgv
 * EN: Shared ABC 46.16 opcode encodings for native AS3 emission.
 * RU: Общие коды операций ABC 46.16 для нативной трансляции AS3.
 */
#ifndef FIR_ABC_OPCODES_H
#define FIR_ABC_OPCODES_H


/* EN: ABC 46.16 instructions used by the scalar lowering.
 * RU: Инструкции ABC 46.16 для скалярного понижения. */
enum
{
    ABC_THROW = 0x03,       /* Raise the stacked value. / Бросить значение со стека. */
    ABC_GET_SUPER = 0x04,   /* Read a trait starting at the lexical base. / Прочитать член от лексической базы. */
    ABC_SET_SUPER = 0x05,   /* Write a trait starting at the lexical base. / Записать член от лексической базы. */
    ABC_DEFAULT_XML_LATE = 0x07, /* Set XML default from the stack. / Задать пространство XML со стека. */
    ABC_JUMP = 0x10,         /* Relative branch. / Переход. */
    ABC_IF_TRUE = 0x11,      /* Branch on Boolean true. / Ветка при true. */
    ABC_POP_SCOPE = 0x1d,    /* Retire a lexical scope. / Снять область видимости. */
    ABC_NEXTNAME = 0x1e,     /* Read the current property name. / Получить имя свойства. */
    ABC_PUSH_NULL = 0x20,    /* Null superclass for an interface. / База интерфейса. */
    ABC_UNDEFINED = 0x21,    /* Uninitialized dynamic value. / Значение undefined. */
    ABC_NEXTVALUE = 0x23,    /* Read the current property value. / Получить значение свойства. */
    ABC_POP = 0x29,          /* Discard an evaluated stack value. / Отбросить значение со стека. */
    ABC_DUP = 0x2a,          /* Copy the top stack value. / Скопировать вершину стека. */
    ABC_FALSE = 0x27,        /* Logical false. / Логическое false. */
    ABC_TRUE = 0x26,         /* Logical true. / Логическое true. */
    ABC_STRING = 0x2c,       /* Counted string pool entry. / Строка из пула. */
    ABC_INT = 0x2d,          /* Signed integer pool entry. / Целое из пула. */
    ABC_DOUBLE = 0x2f,       /* Double pool entry. / Вещественное из пула. */
    ABC_PUSH_SCOPE = 0x30,   /* Publish the script receiver scope. / Опубликовать область скрипта. */
    ABC_HASNEXT2 = 0x32,     /* Advance an enumeration cursor in two locals. / Продвинуть курсор в двух регистрах. */
    ABC_NEW_FUNCTION = 0x40, /* Bind a method to the current scopes. / Связать метод с областями. */
    ABC_CALL_VALUE = 0x41,   /* Invoke function and receiver values. / Вызвать значения функции и получателя. */
    ABC_CONSTRUCT = 0x42,    /* Construct a value with arguments. / Создать объект с аргументами. */
    ABC_CALL_SUPER = 0x45,  /* Call a base trait and leave the result. / Вызвать базовый член с результатом. */
    ABC_CALL_PROPERTY = 0x46, /* Call an instance method and retain its result. / Вызвать метод с результатом. */
    ABC_RETURN = 0x47,       /* Return from the script. / Выйти из скрипта. */
    ABC_RETURN_VALUE = 0x48,/* Return a stack value. / Вернуть значение. */
    ABC_CONSTRUCT_SUPER = 0x49, /* Invoke a base initializer. / Вызвать инициализатор базы. */
    ABC_CALL_LEX = 0x4c,     /* Invoke a package function. / Вызвать функцию пакета. */
    ABC_CALL_SUPER_VOID = 0x4e, /* Call a base trait and discard the result. / Вызвать базовый член без результата. */
    ABC_CALL_VOID = 0x4f,    /* Invoke a property and discard the result. / Вызвать свойство. */
    ABC_NEW_OBJECT = 0x55,  /* Build a literal Object from name and value pairs. / Создать литерал Object. */
    ABC_APPLY_TYPE = 0x53,  /* Specialize a class factory. / Специализировать фабрику классов. */
    ABC_NEW_ARRAY = 0x56,   /* Build a literal Array from stack elements. / Создать литерал Array. */
    ABC_NEW_ACTIVATION = 0x57, /* Allocate the method's lexical storage. / Выделить хранилище активации. */
    ABC_NEW_CLASS = 0x58,   /* Activate a declared class. / Активировать класс. */
    ABC_FIND_STRICT = 0x5d, /* Resolve a package definition. / Найти определение пакета. */
    ABC_GET_LEX = 0x60,     /* Read a resolved definition. / Прочитать определение. */
    ABC_SET_PROPERTY = 0x61, /* Assign a property. / Присвоить свойство. */
    ABC_LOAD = 0x62,         /* Read local. / Прочитать локальную ячейку. */
    ABC_STORE = 0x63,        /* Write local. / Записать локальную ячейку. */
    ABC_SCOPE_OBJECT = 0x65, /* Read a lexical scope by index. / Прочитать область по индексу. */
    ABC_OUTER_SCOPE = 0x67,  /* Load an outer scope by its index. / Прочитать внешнюю область по индексу. */
    ABC_GET_PROPERTY = 0x66, /* Read a property. / Прочитать свойство. */
    ABC_DELETE_PROPERTY = 0x6a, /* Delete a property. / Удалить свойство. */
    ABC_GET_DESCENDANTS = 0x59, /* Select E4X descendants. / Выбрать потомков E4X. */
    ABC_INIT_PROPERTY = 0x68, /* Initialize a property. / Инициализировать свойство. */
    ABC_SET_SLOT = 0x6d,    /* Store a linked activation slot. / Записать связанный слот активации. */
    ABC_TO_STRING = 0x70,    /* Convert to String. / Преобразовать в String. */
    ABC_ESCAPE_XML_TEXT = 0x71, /* Escape an E4X text interpolation. / Экранировать содержимое E4X. */
    ABC_ESCAPE_XML_ATTRIBUTE = 0x72, /* Escape an E4X attribute value. / Экранировать атрибут E4X. */
    ABC_COERCE = 0x80,      /* Coerce to a QName type. / Проверить тип QName. */
    ABC_TO_UINT = 0x74,      /* Normalize to unsigned32. / Нормализовать до unsigned32. */
    ABC_AS_TYPE = 0x86,     /* Test and retain a reference or null. / Сохранить ссылку или null. */
    ABC_AS_TYPE_LATE = 0x87, /* Use a runtime type for a soft cast. / Выполнить мягкое приведение к типу из стека. */
    ABC_IS_TYPE = 0xb2,     /* Test type membership. / Проверить принадлежность типу. */
    ABC_IS_TYPE_LATE = 0xb3, /* Test the type supplied on the stack. / Проверить тип из стека. */
    ABC_COERCE_STRING = 0x85, /* Coerce to String or null. / Привести к String либо null. */
    ABC_TO_INT = 0x73,       /* Normalize to signed32. / Нормализовать до signed32. */
    ABC_NUMBER = 0x75,       /* Convert to Number. / Привести к Number. */
    ABC_BOOL = 0x76,         /* Convert to Boolean. / Привести к Boolean. */
    ABC_TYPE_OF = 0x95,      /* Report the runtime value kind. / Вернуть фактический тип значения. */
    ABC_NOT = 0x96,          /* Boolean negation. / Логическое отрицание. */
    ABC_ADD = 0xa0,          /* Add or concatenate. / Сложить или соединить строки. */
    ABC_SUB = 0xa1,          /* Subtract. / Вычесть. */
    ABC_MUL = 0xa2,          /* Multiply. / Умножить. */
    ABC_DIV = 0xa3,          /* Divide. / Разделить. */
    ABC_REMAINDER = 0xa4,    /* Number remainder. / Остаток Number. */
    ABC_SHIFT_LEFT = 0xa5,   /* Masked left shift. / Сдвиг влево с маской. */
    ABC_SHIFT_RIGHT = 0xa6,  /* Masked signed right shift. / Знаковый сдвиг вправо. */
    ABC_SHIFT_UNSIGNED = 0xa7, /* Masked unsigned shift. / Беззнаковый сдвиг. */
    ABC_AND = 0xa8,          /* Intersection of signed32 operands. / Пересечение signed32. */
    ABC_OR = 0xa9,           /* Union of signed32 operands. / Объединение signed32. */
    ABC_XOR = 0xaa,          /* Exclusive-or of signed32 operands. / Исключающее ИЛИ signed32. */
    ABC_LOOSE_EQUAL = 0xab,  /* Compare scalars with coercion. / Сравнить скаляры с приведением. */
    ABC_EQUAL = 0xac,        /* Compare without conversion. / Сравнить без приведения. */
    ABC_LESS = 0xad,         /* Numeric less-than. / Сравнение меньше. */
    ABC_LESS_EQUAL = 0xae,   /* Ordered <=. / Упорядоченное <=. */
    ABC_GREATER = 0xaf,      /* Ordered >. / Упорядоченное >. */
    ABC_GREATER_EQUAL = 0xb0,/* Ordered >=. / Упорядоченное >=. */
    ABC_INSTANCE_OF = 0xb1, /* Test the constructor's prototype chain. / Проверить цепочку прототипов конструктора. */
    ABC_IN = 0xb4,          /* Test for a key on a receiver. / Проверить наличие ключа у получателя. */
    ABC_INT_ADD = 0xc5,      /* Signed32 wrapping add. / Сложение signed32. */
    ABC_INT_SUB = 0xc6,      /* Signed32 wrapping subtract. / Вычитание signed32. */
    ABC_INT_MUL = 0xc7,      /* Signed32 wrapping multiply. / Умножение signed32. */
    ABC_THIS = 0xd0,       /* Read local zero. / Прочитать локальную ячейку 0. */
    ABC_DEBUG = 0xef,      /* Declare a source local. / Объявить локальную переменную исходника. */
    ABC_DEBUG_LINE = 0xf0,   /* Statement's authored line. / Строка исходного оператора. */
    ABC_DEBUG_FILE = 0xf1    /* Source filename. / Имя исходника. */
};
#endif
