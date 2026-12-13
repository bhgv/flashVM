/* Copyright (c) 2026 bhgv
 * EN: Encode the AVM2 declaration and activation of a native AS3 document class.
 * RU: Записать декларацию и активацию класса документа нативного AS3 в AVM2.
 */
#include "abc_internal.h"
#include "abc_opcodes.h"
#include <stdlib.h>

#define ABC_CLASS_SEALED 1U        /* No dynamic instance slots. / Экземпляр без динамических полей. */
#define ABC_CLASS_FINAL 2U         /* No authored subclasses. / Запрет производных классов. */
#define ABC_TRAIT_CLASS 4U         /* Script class declaration. / Декларация класса. */
#define ABC_SCRIPT_INITIALIZER 0U  /* Script method index. / Индекс метода скрипта. */
#define ABC_CLASS_INITIALIZER 1U   /* Static initialization. / Статический инициализатор. */
#define ABC_INSTANCE_INITIALIZER 2U /* Document constructor. / Конструктор документа. */
#define ABC_DOCUMENT_METHODS 3U    /* Script, class and instance initializers. / Три инициализатора. */


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_class_names(FirAbcProgram *program)
{
    const char *names[FIR_ABC_DISPLAY_DEPTH] = {
        "Object", "flash.events.EventDispatcher", "flash.display.DisplayObject",
        "flash.display.InteractiveObject", "flash.display.DisplayObjectContainer",
        "flash.display.Sprite", "flash.display.MovieClip"
    };
    program->class_scope_count = FIR_ABC_DISPLAY_DEPTH - (program->base == FIR_ABC_SPRITE);
    for (unsigned i = 0; i < program->class_scope_count; ++i)
    {
        program->class_scopes[i] = fir_abc_qname(program, names[i]);
    }
}


/* EN: Fill the script initializer's owned instruction buffer with the scope
 * chain captured by newclass. Bind the resulting class on the script object.
 * RU: Записать в буфер инициализатора цепочку областей для newclass
 * и привязать созданный класс к объекту скрипта. */
static void class_activation(FirAbcBuffer *code, const FirAbcProgram *program)
{
    fir_abc_byte(code, ABC_THIS);
    fir_abc_byte(code, ABC_PUSH_SCOPE);
    fir_abc_byte(code, ABC_SCOPE_OBJECT);
    fir_abc_byte(code, 0);
    for (unsigned i = 0; i < program->class_scope_count; ++i)
    {
        fir_abc_operand(code, ABC_GET_LEX, program->class_scopes[i]);
        fir_abc_byte(code, ABC_PUSH_SCOPE);
    }
    fir_abc_operand(code, ABC_GET_LEX, program->class_scopes[program->class_scope_count - 1]);
    fir_abc_operand(code, ABC_NEW_CLASS, 0);
    for (unsigned i = 0; i < program->class_scope_count; ++i)
    {
        fir_abc_byte(code, ABC_POP_SCOPE);
    }
    fir_abc_operand(code, ABC_INIT_PROPERTY, program->exported);
    fir_abc_byte(code, ABC_RETURN);
}


/* EN: Append one class with three zero-argument signatures and a script trait.
 * RU: Дописать класс с тремя сигнатурами без аргументов и членом скрипта. */
static void declarations(FirAbcBuffer *file, const FirAbcProgram *program)
{
    const unsigned char signature[] = {0, 0, 0, 0}; /* Parameters, result, name and flags. */
    fir_abc_uint(file, ABC_DOCUMENT_METHODS);
    for (unsigned i = 0; i < ABC_DOCUMENT_METHODS; ++i)
    {
        fir_abc_bytes(file, signature, sizeof(signature));
    }
    fir_abc_uint(file, 0); /* No metadata. / Без метаданных. */
    fir_abc_uint(file, 1); /* One instance and one class. / Один экземпляр и класс. */
    fir_abc_uint(file, program->exported);
    fir_abc_uint(file, program->class_scopes[program->class_scope_count - 1]);
    fir_abc_byte(file, ABC_CLASS_SEALED | (program->final_class ? ABC_CLASS_FINAL : 0));
    fir_abc_uint(file, 0); /* No interfaces. / Без интерфейсов. */
    fir_abc_uint(file, ABC_INSTANCE_INITIALIZER);
    fir_abc_uint(file, 0); /* No instance traits. / Без членов экземпляра. */
    fir_abc_uint(file, ABC_CLASS_INITIALIZER);
    fir_abc_uint(file, 0); /* No static traits. / Без статических членов. */
    fir_abc_uint(file, 1); /* One script. / Один скрипт. */
    fir_abc_uint(file, ABC_SCRIPT_INITIALIZER);
    fir_abc_uint(file, 1); /* One exported class trait. / Один экспортируемый член. */
    fir_abc_uint(file, program->exported);
    fir_abc_byte(file, ABC_TRAIT_CLASS);
    fir_abc_uint(file, 1); /* Slot in the script object. / Ячейка объекта скрипта. */
    fir_abc_uint(file, 0); /* Class table index. / Индекс в таблице классов. */
}


/* EN/RU: See abc_internal.h. / См. abc_internal.h. */
void fir_abc_class(FirAbcBuffer *file, const FirAbcProgram *program, const FirModule *module)
{
    FirAbcBuffer entry = {0};
    class_activation(&entry, program);
    if (entry.failed)
    {
        file->failed = 1;
    }
    declarations(file, program);
    const unsigned char class_init[] = {ABC_RETURN}; /* Empty static initializer. / Пустой инициализатор. */
    const unsigned script_depth = 1 + program->class_scope_count;
    const unsigned instance_depth = script_depth + 1;
    fir_abc_uint(file, ABC_DOCUMENT_METHODS);
    fir_abc_body(file, ABC_SCRIPT_INITIALIZER, 2, 1, 0, script_depth, entry.data, entry.size);
    fir_abc_body(file, ABC_CLASS_INITIALIZER, 0, 1, script_depth, script_depth, class_init, sizeof(class_init));
    fir_abc_body(file, ABC_INSTANCE_INITIALIZER, program->stack, (unsigned)module->value_count + 1,
        instance_depth, instance_depth + 1, program->code.data, program->code.size);
    free(entry.data);
}
