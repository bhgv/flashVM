/* Copyright (c) 2026 bhgv
 * [GC:] EN: Private managed slots of the native standard-library values.
 * RU: Закрытые управляемые поля нативных значений стандартной библиотеки.
 */
#ifndef FVM_AVM2_LIBRARY_VALUES_HPP
#define FVM_AVM2_LIBRARY_VALUES_HPP
#include "native_library.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
struct Property; /* Verified static access. */


enum LibrarySlot
{
    LibraryId,     /* Exact GlobalNative tag. */
    LibraryFirst,  /* First class-specific value. */
    LibrarySecond, /* Second class-specific value. */
    LibraryThird,  /* Third class-specific value. */
    LibraryFourth, /* Fourth class-specific value. */
    LibraryFifth,  /* Fifth class-specific value. */
    LibrarySixth   /* Sound extraction cursor in output frames. */
};

/* [GC:] EN: Allocate an empty value of id and publish it for the caller to root.
 * RU: Выделить пустое значение id и вернуть его для удержания вызывающим. */
FVM_Result new_library_value(FVM_Context *context, GlobalNative id, FVM_Value &out);

/* [GC:] EN: Materialize a public Namespace from a borrowed constant-pool URI.
 * RU: Создать управляемый Namespace из заимствованного URI пула констант. */
FVM_Result namespace_constant(FVM_Context *context, FVM_Value &value);


/* EN: Access a current application-domain facade without adding an ownership cycle in C++.
 * RU: Получить представление текущего домена приложений через управляемые ссылки. */
FVM_Result application_domain(FVM_Object &domain, FVM_Value &out);
FVM_Result security_domain(FVM_Context *context, FVM_Value &out);
FVM_Result parent_application_domain(FVM_Object &child, FVM_Object &origin);
FVM_Result read_parent_domain(FVM_Object &scope, FVM_Value &out);


/* [GC:] EN: Publish this movie in target before its first frame. The rooted
 * facade retains each imported plan and is reused for every member.
 * RU: Опубликовать фильм в target до его первого кадра. Удерживаемый
 * фасад хранит все планы загрузки и используется каждым участником домена. */
FVM_Result bind_application_domain(FVM_Object &domain, FVM_Object &target);


/* [GC:] EN: Include a rooted plan in another facade's exact definition search.
 * Its class and script scopes continue to use their original facade.
 * RU: Включить удерживаемый план в поиск определений другого представления.
 * Области классов и скриптов сохраняют исходное представление. */
FVM_Result reference_application_plan(FVM_Object &domain, FVM_Object &target);


/* [GC:] EN: Search scope and its parents for name using the caller's budget.
 * Probe mode returns true without initializing a script. Missing names return
 * NOT_FOUND. Scope and the counted name remain rooted for the call.
 * RU: Найти name в scope и его родителях с бюджетом вызывающего. Проверка
 * возвращает true без инициализации скрипта. Отсутствие имени даёт NOT_FOUND.
 * Область и строка с длиной удерживаются до возврата. */
FVM_Result lookup_application_definition(Script &script, FVM_Object &scope, const FVM_Value &name,
                                         bool probe, size_t available, unsigned int depth, FVM_Value &out);


/* [GC:] EN: Resolve an exact package name's exporting global in the current or a parent domain.
 * Initialize its script within available/depth. Missing or unsupported exports return NOT_FOUND.
 * RU: Найти глобал точного имени пакета в текущем или родительском домене и
 * инициализировать его скрипт в пределах available/depth. При отсутствии вернуть NOT_FOUND. */
FVM_Result resolve_package_global(Script &script, const Property &binding, size_t available,
                                  unsigned int depth, FVM_Value &out);


/* [GC:] EN: Resolve a verified package type's declaring plan and class index.
 * The caller may borrow the plan until the next safe point. Missing definitions raise VerifyError.
 * RU: Найти план и номер класса проверенного типа пакета. План заимствуется
 * до следующей безопасной точки. Отсутствие определения вызывает VerifyError. */
FVM_Result resolve_application_class(Script &script, size_t property, size_t available, unsigned int depth,
                                     FVM_AVM2Movie *&domain, size_t &klass);


/* [GC:] EN: Match a rooted value to a visible class without invoking an initializer.
 * An absent class or an incompatible value sets matched to false.
 * RU: Сопоставить удерживаемое значение с видимым классом без вызова инициализатора.
 * При отсутствии класса либо несовместимости вернуть matched = false. */
FVM_Result match_application_class(const FVM_AVM2Movie &movie, FVM_ExecutionWorkScope &work,
                                   size_t property, const FVM_Value &value, bool &matched);
}
#endif
