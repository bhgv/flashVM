/* Copyright (c) 2026 bhgv
 * EN: Public C ABI tutorial for injecting local and remote functions into AS3.
 * RU: Учебник открытого C ABI: передача локальной и удалённой функции в AS3.
 */
#include "lesson.h"
#include "flashvm/avm1_external.h"
#include "flashvm/execution_mode.h"
#include "flashvm/exception.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include "flashvm/movieclip.h"
#include "flashvm/native_module.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* EN: Report the failed API check, then let the outer owner clean up.
 * RU: Показать ошибку API и передать очистку внешнему владельцу. */
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"lease button:%d: %s\n", __LINE__, #x); return 0; } } while (0)
#define MOVIE_BUDGET 65536u /* Small tutorial SWF budget / Лимит учебного SWF. */


/* EN: Approve the movie's three callback names; expose no other host operations.
 * RU: Разрешить три имени обработчиков; не выдавать другие операции хоста. */
static FVM_Result authorize(FVM_Context *context, unsigned operation, const char *source,
    const char *name, unsigned argc, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    (void)context; /* No context mutation / Без изменения контекста. */
    (void)source; /* Host loaded the trusted tutorial / Хост загрузил доверенный пример. */
    (void)argc; /* Registration carries no args / Нет аргументов. */
    (void)args; /* No borrowed arguments used / Аргументы не используются. */
    (void)out; /* Authorization uses result status / Разрешение через статус. */
    (void)userdata; /* No persistent state / Без состояния. */
    if (operation == FVM_AVM1_EXTERNAL_REGISTER &&
        (!strcmp(name, "setHandler") || !strcmp(name, "press") || !strcmp(name, "lastResult"))) {
        return FVM_OK; /* These are film entry points / Входы фильма. */
    } /* All other names denied / Остальные запрещены. */
    return FVM_NOT_FOUND; /* Host operation absent / Нет операции. */
}


/* EN: Load the source-built SWF from an explicitly chosen local path.
 * RU: Загрузить собранный из исходника SWF по указанному локальному пути. */
static int load_movie(FVM_Context *context, const char *path)
{
    FILE *file = fopen(path, "rb"); /* Host-only I/O / Ввод хоста. */
    unsigned char *bytes;
    size_t size;
    int ok;
    if (!file) {
        return 0; /* Missing build product / Нет результата сборки. */
    } /* File is now owned / Файл во владении. */
    bytes = (unsigned char *)malloc(MOVIE_BUDGET); /* Bound temporary memory / Ограниченный буфер. */
    if (!bytes) {
        fclose(file); /* Release the open file / Закрыть. */
        return 0; /* Allocation failed / Нет памяти. */
    } /* Buffer is owned by host / Буфер хоста. */
    size = fread(bytes, 1, MOVIE_BUDGET, file); /* Read no more than budget / Ограниченное чтение. */
    ok = !ferror(file) && feof(file) && size && fvm_load_memory(context, bytes, size) == FVM_OK;
    fclose(file); /* Input file no longer needed / Файл больше не нужен. */
    free(bytes); /* Loader owns its internal parsed movie / Загрузчик хранит фильм. */
    return ok; /* Full movie loaded / Фильм загружен. */
}


/* EN: Send the Function object as a regular argument to the authored AS3 setter.
 * Passing null disconnects the button before module retirement.
 * RU: Передать Function обычным аргументом setter AS3. Null отключает кнопку.
 */
static int connect_handler(FVM_Context *context, FVM_Object *function)
{
    FVM_Value argument, result; /* Borrowed argument, immediate result / Аргумент и ответ. */
    fvm_value_undefined(&argument); /* Initialize the whole C value / Инициализировать. */
    argument.type = function ? FVM_VALUE_OBJECT : FVM_VALUE_NULL; /* Function or null / Функция либо null. */
    argument.object = function; /* Context-owned reference / Ссылка контекста. */
    return fvm_avm1_external_invoke(context, "setHandler", 1, &argument, &result) == FVM_OK;
}


/* EN: Deliver an actual pointer click and read the authored method's result.
 * RU: Доставить реальный клик указателя и прочитать результат метода AS3. */
static int click(FVM_Context *context, double expected)
{
    FVM_Value result;
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 25, 30) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 25, 30) == FVM_OK);
    CHECK(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 25, 30) == FVM_OK);
    CHECK(fvm_avm1_external_invoke(context, "lastResult", 0, NULL, &result) == FVM_OK);
    CHECK(result.type == FVM_VALUE_NUMBER && result.number == expected);
    printf("button result = %.0f\n", result.number); /* Show which implementation ran / Показать ответ. */
    return 1; /* Click and result verified / Клик подтверждён. */
}


/* EN: Select functions in one living movie. Handles are returned for cleanup
 * on every failure, and state survives until the owner is destroyed.
 * RU: Сменить функции в одном фильме. Handle остаются для очистки при ошибке;
 * состояние сохраняется до уничтожения владельца. */
static int run(FVM_Context *context, const char *movie, const char *path,
    const FVM_StyxRpcLoadSpec *spec, FVM_NativeModule **module)
{
    FVM_Object *root = NULL, *local = NULL, *remote = NULL;
    FVM_NativeLease lease = 0;
    FVM_Value proxy, argument, result;
    CHECK(load_movie(context, movie));
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_avm1_set_external_host(context, authorize, NULL) == FVM_OK);
    CHECK(fvm_swf_root(context, &root) == FVM_OK);
    {
        FVM_Result ready = fvm_movieclip_advance(context, root, 1);
        if (ready != FVM_OK) {
            FVM_Value error, message;
            fprintf(stderr, "movie initialization: %d\n", ready);
            if (fvm_exception_get(context, &error) == FVM_OK) {
                if (error.type == FVM_VALUE_OBJECT &&
                    fvm_object_get(context, error.object, "message", &message) == FVM_OK &&
                    message.type == FVM_VALUE_STRING) {
                    fprintf(stderr, "%s\n", message.string);
                } else if (error.type == FVM_VALUE_STRING) {
                    fprintf(stderr, "%s\n", error.string);
                }
            }
            return 0;
        }
    }
    CHECK(fvm_native_module_open(context, path, NULL, module) == FVM_OK); /* Trusted DSO / Библиотека. */
    CHECK(fvm_native_module_function(*module, 0, NULL, &local) == FVM_OK); /* Private export / Экспорт. */
    CHECK(fvm_gc_pin(context, local) == FVM_OK); /* [GC:] Retain saved reference through close / Корень. */
    CHECK(connect_handler(context, local)); /* Pass Function to AS3 / Передать функцию. */
    CHECK(fvm_gc_collect(context, NULL) == FVM_OK); /* Stress saved roots / Проверка корней. */
    CHECK(click(context, 141)); /* C adds 100 to 41 / C прибавляет 100. */
    if (spec) {
        CHECK(fvm_styxrpc_module_load(context, spec, &proxy) == FVM_OK); /* Verified proxy / Прокси. */
        CHECK(fvm_gc_pin(context, proxy.object) == FVM_OK); /* [GC:] Keep until explicit unload / Удержать. */
        CHECK(fvm_styxrpc_module_lease(context, proxy.object, "next", &remote, &lease) == FVM_OK); /* Exact method. */
        CHECK(fvm_gc_pin(context, remote) == FVM_OK); /* [GC:] Saved remote reference / Сохранить ссылку. */
        fvm_value_number(&argument, 0); /* Provider deliberately raises / Провайдер отклоняет ноль. */
        CHECK(fvm_function_invoke(context, remote, NULL, 1, &argument, &result) == FVM_EXCEPTION);
        CHECK(fvm_exception_get(context, &result) == FVM_OK && result.type == FVM_VALUE_STRING);
        CHECK(!strcmp(result.string, "Styx RPC remote function failed"));
        CHECK(fvm_exception_clear(context) == FVM_OK); /* Recover before next click / Снять исключение. */
        puts("Dis provider rejected zero"); /* Confirm real remote failure / Удалённая ошибка. */
        CHECK(connect_handler(context, remote)); /* Same AS3 instance / Тот же экземпляр. */
    } else {
        CHECK(connect_handler(context, NULL)); /* No remote provider / Отключить кнопку. */
    } /* Old function still pinned by host / Старая функция ещё закреплена. */
    CHECK(fvm_native_module_close(*module) == FVM_OK); /* Retire all DSO exports / Выгрузить. */
    *module = NULL; /* Handle consumed on successful close / Handle закрыт. */
    fvm_value_number(&argument, 41); /* Value used in the original click / Аргумент. */
    CHECK(fvm_function_invoke(context, local, NULL, 1, &argument, &result) == FVM_NOT_FOUND);
    puts("saved local handler revoked"); /* No call into unloaded code / Код выгружен. */
    CHECK(fvm_gc_unpin(context, local) == FVM_OK); /* [GC:] Release saved local reference / Снять корень. */
    if (spec) {
        CHECK(click(context, 42)); /* Limbo adds 1 over the existing Styx session. */
        CHECK(connect_handler(context, NULL)); /* Clear UI before retirement / Отключить UI. */
        CHECK(fvm_styxrpc_module_unload(context, proxy.object) == FVM_OK); /* Retire proxy / Закрыть прокси. */
        CHECK(fvm_function_invoke(context, remote, NULL, 1, &argument, &result) == FVM_NOT_FOUND);
        CHECK(fvm_native_lease_revoke(context, lease) == FVM_NOT_FOUND); /* Group already revoked / Уже отозвана. */
        puts("saved remote handler revoked"); /* No request to DisVM / Без запроса в DisVM. */
        CHECK(fvm_gc_unpin(context, remote) == FVM_OK); /* [GC:] Release saved remote function / Освободить. */
        CHECK(fvm_gc_unpin(context, proxy.object) == FVM_OK); /* [GC:] Release proxy / Освободить прокси. */
        CHECK(click(context, 42)); /* Disconnected UI retains last result / UI хранит число. */
    } else {
        CHECK(click(context, 141)); /* Disconnected UI retains last result / UI хранит число. */
    } /* Both paths exercised / Оба варианта. */
    return 1; /* Lesson successful / Успех. */
}


/* EN/RU: See lesson.h. / См. lesson.h. */
int lease_button_lesson(const char *movie, const char *library, const FVM_StyxRpcLoadSpec *spec)
{
    FVM_Config config; /* Runtime configuration / Настройка. */
    FVM_Runtime *runtime = NULL; /* Own all test contexts / Владелец контекстов. */
    unsigned i; /* Test interpreter and native JIT / Два режима. */
    int ok = 1; /* Preserve failure / Сохранить отказ. */
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK) {
        return 0; /* Runtime unavailable / Runtime недоступен. */
    } /* Runtime alive / Runtime создан. */
    for (i = 0; i < 2 && ok; ++i) {
        FVM_Context *context = NULL; /* One fresh owner / Новый владелец. */
        FVM_NativeModule *module = NULL; /* Close also on failure / Закрыть при отказе. */
        FVM_ExecutionStats stats; /* Verify actual execution / Проверить режим. */
        FVM_ExecutionMode mode = i ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
        if (i && !fvm_jit_available()) {
            continue; /* Unsupported platform / Нет JIT. */
        } /* Execute only available modes / Доступные режимы. */
        stats.struct_size = sizeof(stats); /* Versioned statistics / Размер структуры. */
        ok = fvm_context_create(runtime, &context) == FVM_OK &&
            fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            run(context, movie, library, spec, &module) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (i ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
        if (context) {
            fvm_context_destroy(context); /* Retire all roots before transport closes / Освободить корни. */
        } /* Detached module remains safe to close / Отсоединённый handle. */
        if (module && fvm_native_module_close(module) != FVM_OK) {
            ok = 0; /* Report unload failure / Ошибка выгрузки. */
        } /* Module fully closed / Модуль закрыт. */
        printf("lease button mode=%u %s\n", (unsigned)mode, ok ? "PASS" : "FAIL");
    } /* No surviving context / Нет контекста. */
    fvm_runtime_destroy(runtime); /* Release VM runtime / Освободить runtime. */
    return ok; /* Report test result / Итог. */
}
