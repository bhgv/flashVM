/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared identities and dispatch for the Player 9 host and diagnostic APIs.
 * RU: Общие идентификаторы и вызовы системных и диагностических API Player 9.
 */
#ifndef FVM_AVM2_NATIVE_LIBRARY_HPP
#define FVM_AVM2_NATIVE_LIBRARY_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Activation;
class Script;

/* EN: Resolve exact package names and reference types.
 * RU: Разрешать точные имена пакетов и типы ссылок. */
bool library_name(const FVM_Value &name, unsigned int packages, Name &out);
bool library_class(GlobalNative id);
Type library_type(GlobalNative id);
const char *library_class_name(GlobalNative id);
GlobalNative library_base(GlobalNative id);
bool library_reference(Type type);
bool library_instance(FVM_Context *context, const FVM_Value &receiver, Type type);
GlobalNative library_value_id(FVM_Context *context, const FVM_Value &receiver);


/* EN: Shader classes and their dynamic instances (SWF 10).
 * RU: Классы Shader и их динамические экземпляры (SWF 10). */
inline bool shader_class(GlobalNative id)
{
    return id >= NativeShader && id <= NativeShaderFilter;
}
inline bool shader_dynamic(GlobalNative id)
{
    return id >= NativeShaderData && id <= NativeShaderInput;
}

/* [GC:] EN: Resolve a namespace value or a function in the current lexical domain.
 * RU: Разрешить значение пространства имён либо функцию в текущем домене. */
bool library_namespace(GlobalNative id);
FVM_Result library_namespace_value(Script &script, GlobalNative id, FVM_Value &out);
bool library_function(GlobalNative id);
GlobalNative library_bound_function(const FVM_Value &name);
const char *library_function_name(GlobalNative id);
size_t library_function_arity(GlobalNative id);

/* [GC:] EN: Read or write one public library property on a rooted receiver.
 * RU: Прочитать или записать открытое свойство удерживаемого получателя. */
FVM_Result read_library_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);
FVM_Result write_library_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value);
size_t library_method_arity(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name);

/* [GC:] EN: Run library methods in the current activation's rooted call and budget.
 * RU: Выполнить библиотечные методы с корнями и бюджетом текущей активации. */
class LibraryOperation
{
    Activation &frame_; /* Active caller and interpretation context. */

    /* [GC:] EN: Execute one sampler operation selected by its verified token.
     * RU: Выполнить операцию профилирования по проверенному маркеру. */
    FVM_Result sampler(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Construct a domain token or a LoaderContext record.
     * RU: Создать маркер домена либо запись LoaderContext. */
    FVM_Result construct_domain(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Resolve an exact definition by name starting at scope.
     * RU: Найти точное определение по имени из области scope. */
    FVM_Result lookup(FVM_Object *scope, const FVM_Value &name, bool exists, FVM_Value &out);

    /* [GC:] EN: Execute a static host method, using only existing owner services.
     * RU: Выполнить статический системный метод через существующую службу владельца. */
    FVM_Result host(GlobalNative id, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Dispatch a typed System request through the admitted owner service.
     * RU: Передать типизированный запрос System разрешённой службе владельца. */
    FVM_Result system_method(const FVM_Value &name, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Apply an optional owner GC scheduling hint via the shared C ABI.
     * RU: Применить необязательную подсказку планировщику GC через общий C ABI. */
    FVM_Result system_gc_hint(size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Read an English error template or throw the caller's constructed type.
     * RU: Прочитать английский шаблон ошибки или выбросить экземпляр заданного класса. */
    FVM_Result error_method(bool throws, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read a settings snapshot or apply supplied settings through normal property access.
     * RU: Снять настройки или применить переданные значения обычным доступом к свойствам. */
    FVM_Result xml_settings(const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);

  public:

    /* EN: Borrow frame for one native operation. RU: Заимствовать кадр на один нативный вызов. */
    explicit LibraryOperation(Activation &frame) : frame_(frame) {}

    /* [GC:] EN: Publish the requested class, global call or member call when valid.
     * RU: При успехе вернуть созданное значение класса, результат функции либо метода. */
    FVM_Result construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Create the sealed request or match a face in this movie.
     * RU: Создать закрытую запись или найти начертание в текущем фильме. */
    FVM_Result construct_description(const FVM_Value &klass, size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Validate the nine public SWF10 fields and retain the rectangle.
     * RU: Проверить девять открытых полей SWF10 и удержать прямоугольник. */
    FVM_Result construct_font_metrics(const FVM_Value &klass, size_t count,
        const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Read real face metrics for the rooted format in the calling movie.
     * RU: Прочитать метрики шрифта для удерживаемого формата вызывающего фильма. */
    FVM_Result get_font_metrics(FVM_Object &record, size_t count, FVM_Value &out);


    /* [GC:] EN: Create a rooted element style after validating its fields.
     * RU: Создать удерживаемый стиль после проверки полей. */
    FVM_Result construct_element_format(const FVM_Value &klass, size_t count,
                                        const FVM_Value *args, FVM_Value &out);
    FVM_Result compatible_description(size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Construct a managed leaf with checked, rooted operands.
     * RU: Создать управляемый лист с проверенными удерживаемыми операндами. */
    FVM_Result construct_content_element(const FVM_Value &klass, GlobalNative id,
        size_t count, const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Coerce group method operands in the rooted activation.
     * RU: Привести операнды метода группы в удерживаемой активации. */
    FVM_Result content_group_method(FVM_Object &record, const FVM_Value &name, size_t count,
        const FVM_Value *args, FVM_Value &out);


    /* [GC:] EN: Build checked FTE configuration from rooted operands.
     * RU: Построить проверенную конфигурацию FTE из удерживаемых операндов. */
    /* [GC:] EN: Coerce arguments and invoke common native line-chain operations.
     * RU: Привести аргументы и вызвать общие нативные операции цепочки строк. */
    FVM_Result fte_block_method(FVM_Object &record, const FVM_Value &name, size_t count,
        const FVM_Value *args, FVM_Value &out);
    FVM_Result construct_fte_config(const FVM_Value &klass, GlobalNative id,
        size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Construct a locale-specific justifier in the current movie.
     * RU: Создать выравниватель для локали в текущем ролике. */
    FVM_Result fte_justifier_for_locale(size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Stage and publish UTF-16 replacement on a rooted TextElement.
     * RU: Подготовить и опубликовать замену UTF-16 в удерживаемом TextElement. */
    FVM_Result replace_content_text(FVM_Object &record, size_t count,
        const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Construct a retained GraphicsPath; append through the common C ABI.
     * RU: Создать сохраняемый GraphicsPath; добавлять через общий C ABI. */
    FVM_Result construct_graphics_path(const FVM_Value &klass, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Construct a typed graphics-data record with managed fields.
     * RU: Создать типизированную запись graphics-data с управляемыми полями. */
    FVM_Result construct_graphics_data(const FVM_Value &klass, GlobalNative id,
        size_t count, const FVM_Value *args, FVM_Value &out);
    FVM_Result graphics_path_method(FVM_Object &path, const FVM_Value &name, size_t count,
                                   const FVM_Value *args, FVM_Value &out);
    FVM_Result global(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out);
    FVM_Result call(const FVM_Value &receiver, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Read a static slot whose value depends on the caller's domain.
     * RU: Прочитать статическое поле, зависящее от домена вызывающего. */
    FVM_Result contextual(const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out);
};
}
#endif
