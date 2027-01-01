/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise the limited FRE native ByteArray method table, exact
 * endian values, atomic result/growth budgets and AIR SWF51 caller modes.
 * RU: Проверить ограниченную таблицу методов ByteArray FRE, endian,
 * атомарность бюджетов результата/роста и режимы вызова AIR SWF51.
 */
#include "native_module/guest.hpp"
#include "../src/capi/fre_values_private.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/byte_array_shared.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/standard/date_calendar.hpp"
#include "../src/avm2/vector3d.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/avm2/matrix3d.hpp"
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/air.h"
#include "flashvm/fre.h"
#include "flashvm/jit.h"
#include "flashvm/execution_mode.h"
#include <cstdio>
#include <cstring>
#include <limits>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"FRE methods:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

bool passed = false; /* Callback verification / Проверка обработчика. */
bool short_budget = false; /* One byte below exact bound / На байт меньше. */


/* EN: Borrow one ASCII API name as uint8_t bytes.
 * RU: Заимствовать имя API ASCII как байты uint8_t. */
const uint8_t *name(const char *text)
{
    return reinterpret_cast<const uint8_t *>(text);
}


/* EN: Use a never-issued sentinel for unchanged output checks.
 * RU: Использовать недопустимый токен проверки неизменного выхода. */
FREObject sentinel()
{
    return reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
}


/* EN: Set the exact position without a guest setter.
 * RU: Установить точную позицию без setter гостя. */
bool seek(FREObject bytes, uint32_t position)
{
    FREObject value = 0;
    return FRENewObjectFromUint32(position,&value) == FRE_OK &&
        FRESetObjectProperty(bytes,name("position"),value,0) == FRE_OK;
}


/* EN: Read cursor using the existing native data property.
 * RU: Прочитать курсор через существующее свойство данных. */
bool at(FREObject bytes, uint32_t position)
{
    FREObject value = 0;
    uint32_t n = 0;
    return FREGetObjectProperty(bytes,name("position"),&value,0) == FRE_OK &&
        FREGetObjectAsUint32(value,&n) == FRE_OK && n == position;
}


/* EN: Call an exact integer writer; void result is null and exception
 * remains unchanged. RU: Вызвать точную запись числа; void возвращает
 * null, выход исключения неизменен. */
bool put(FREObject bytes, const char *method, double n)
{
    FREObject value = 0, out = sentinel(), exception = sentinel();
    return FRENewObjectFromDouble(n,&value) == FRE_OK &&
        FRECallObjectMethod(bytes,name(method),1,&value,&out,&exception) == FRE_OK &&
        !out && exception == sentinel();
}


/* EN: Verify exact signed or unsigned numeric read without script coercion.
 * RU: Проверить точное знаковое либо беззнаковое чтение без приведения. */
bool get(FREObject bytes, const char *method, double expected)
{
    FREObject out = sentinel(), exception = sentinel();
    double n = 0;
    return FRECallObjectMethod(bytes,name(method),0,0,&out,&exception) == FRE_OK &&
        FREGetObjectAsDouble(out,&n) == FRE_OK && n == expected && exception == sentinel();
}


#include "fre_method_fields.inc"
#include "fre_method_transfer.inc"
#include "fre_method_codec.inc"
#include "fre_method_charset.inc"
#include "fre_method_amf.inc"
#include "fre_method_date.inc"
#include "fre_method_spatial.inc"
#include "fre_method_matrix3d.inc"
#include "fre_method_vectors.inc"
#include "fre_method_sequences.inc"


/* EN: Verify the byte sequence and failure atomicity on a local argument.
 * RU: Проверить последовательность байтов и атомарность ошибок локального аргумента. */
bool exercise(uint32_t argc, FREObject argv[])
{
    CHECK(transfer_fields() && codec_fields() && charset_fields() && amf_fields() && legacy_fields() && date_fields());
    CHECK(spatial_fields());
    CHECK(matrix3d_fields());
    CHECK(vector_fields());
    CHECK(vector_sequences());
    CHECK(matrix3d_parts());
    FREObject fields = 0;
    CHECK(FRENewObject(name("ByteArray"),0,0,&fields,0) == FRE_OK && floating_fields(fields));
    CHECK(FRENewObject(name("ByteArray"),0,0,&fields,0) == FRE_OK && string_fields(fields));
    CHECK(argc == 1 && seek(argv[0],0));
    const FREObject bytes = argv[0];
    FREObject value = 0, out = sentinel(), exception = sentinel();
    const uint8_t little[] = "littleEndian";
    CHECK(FRENewObjectFromUTF8(sizeof(little),little,&value) == FRE_OK);
    CHECK(FRESetObjectProperty(bytes,name("endian"),value,0) == FRE_OK);
    CHECK(put(bytes,"writeByte",-1) && put(bytes,"writeShort",-32768) &&
        put(bytes,"writeInt",-2147483648.0) && put(bytes,"writeUnsignedInt",4294967295.0));
    CHECK(FRENewObjectFromBool(1,&value) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeBoolean"),1,&value,0,&exception) == FRE_OK);
    CHECK(at(bytes,12));
    FREByteArray view = {0,0};
    const uint8_t expected[] = {255,0,128,0,0,0,128,255,255,255,255,1};
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK && view.length == sizeof(expected) &&
        !std::memcmp(view.bytes,expected,sizeof(expected)));
    CHECK(FRECallObjectMethod(bytes,name("readByte"),0,0,&out,&exception) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(bytes) == FRE_OK && out == sentinel() && exception == sentinel());
    CHECK(seek(bytes,0) && get(bytes,"readByte",-1) && seek(bytes,0) && get(bytes,"readUnsignedByte",255));
    CHECK(get(bytes,"readShort",-32768) && seek(bytes,1) && get(bytes,"readUnsignedShort",32768));
    CHECK(get(bytes,"readInt",-2147483648.0) && get(bytes,"readUnsignedInt",4294967295.0));
    uint32_t boolean = 0;
    CHECK(FRECallObjectMethod(bytes,name("readBoolean"),0,0,&out,&exception) == FRE_OK &&
        FREGetObjectAsBool(out,&boolean) == FRE_OK && boolean == 1);
    out = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("readInt"),0,0,&out,&exception) == FRE_ILLEGAL_STATE && at(bytes,12));
    CHECK(FRECallObjectMethod(bytes,name("readObject"),0,0,&out,&exception) == FRE_ILLEGAL_STATE);
    CHECK(FRECallObjectMethod(bytes,name("writeByte"),1,0,&out,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRECallObjectMethod(bytes,name("writeByte"),1,&value,&out,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObjectFromDouble(1.5,&value) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeInt"),1,&value,&out,&exception) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObjectFromInt32(-1,&value) == FRE_OK);
    CHECK(FRECallObjectMethod(bytes,name("writeUnsignedInt"),1,&value,&out,&exception) == FRE_TYPE_MISMATCH);
    value = sentinel();
    CHECK(FRECallObjectMethod(bytes,name("writeByte"),1,&value,&out,&exception) == FRE_INVALID_OBJECT);
    CHECK(FRECallObjectMethod(sentinel(),name("readByte"),0,0,&out,&exception) == FRE_INVALID_OBJECT);
    CHECK(out == sentinel() && exception == sentinel() && at(bytes,12));
    CHECK(seek(bytes,0) && FRECallObjectMethod(bytes,name("readByte"),0,0,0,0) == FRE_OK && at(bytes,1));
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK && view.length == sizeof(expected) &&
        !std::memcmp(view.bytes,expected,sizeof(expected)) && FREReleaseByteArray(bytes) == FRE_OK);
    /* EN: Exercise big-endian write beyond the end with a zero-filled gap.
     * RU: Проверить big-endian запись за концом с нулевым промежутком. */
    const uint8_t big[] = "bigEndian";
    CHECK(FRENewObjectFromUTF8(sizeof(big),big,&value) == FRE_OK && FRESetObjectProperty(bytes,name("endian"),value,0) == FRE_OK);
    CHECK(seek(bytes,14) && put(bytes,"writeShort",0x1234) && seek(bytes,12));
    CHECK(get(bytes,"readUnsignedShort",0) && get(bytes,"readUnsignedShort",0x1234));
    return true;
}


/* EN: FRE callback returns the same retained byte argument for host inspection.
 * RU: Обработчик возвращает тот же удерживаемый аргумент для проверки хостом. */
FREObject call(FREContext, void *, uint32_t argc, FREObject argv[])
{
    passed = exercise(argc,argv);
    return passed ? argv[0] : 0;
}


/* EN: Register the actual guest callback.
 * RU: Зарегистрировать настоящий обработчик гостя. */
void publish(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {name("methods"),0,call};
    *count = 1;
    *table = &entry;
}


/* EN: Supply lifecycle functions. RU: Выдать функции жизненного цикла. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = publish;
    *finish = 0;
}


/* EN: Refuse both directions without changing output for a protected buffer.
 * RU: Отказать в обеих операциях без изменения выхода для защищённого буфера. */
FREObject protected_buffer(FREContext, void *expected, uint32_t argc, FREObject argv[])
{
    const FREResult status = *static_cast<const FREResult *>(expected);
    FREObject out = sentinel(), exception = sentinel();
    passed = argc == 2 &&
        FRECallObjectMethod(argv[0],name("compress"),0,0,&out,&exception) == status &&
        FRECallObjectMethod(argv[0],name("readByte"),0,0,&out,&exception) == status &&
        FRECallObjectMethod(argv[0],name("writeByte"),1,argv+1,&out,&exception) == status &&
        out == sentinel() && exception == sentinel();
    if (passed && status == FRE_ILLEGAL_STATE)
    {
        FREObject local = 0;
        passed = FRENewObject(name("ByteArray"),0,0,&local,0) == FRE_OK &&
            FRECallObjectMethod(local,name("readBytes"),1,argv,&out,&exception) == status &&
            FRECallObjectMethod(local,name("writeBytes"),1,argv,&out,&exception) == status &&
            out == sentinel() && exception == sentinel();
    }
    return 0;
}


/* [GC:] EN: Check refusal for altered descriptors, private prefixes, weak
 * domain subscriptions and shared arena backing without touching their data.
 * RU: Проверить отказ для изменённых дескрипторов, частичных буферов,
 * слабой подписки домена и общей памяти без изменения данных. */
bool protection(FVM_Context *owner, FVM_Object *domain)
{
    FVM_Value args[2], out;
    CHECK(fvm_avm2::new_byte_array(owner,3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    args[1] = number(42);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,args[0]);
    CHECK(data);
    data->data.push_back(71);
    FREResult expected = FRE_NO_SUCH_NAME;
    args[0].object->properties.set("compress",args[1]);
    args[0].object->properties.set("readByte",args[1]);
    args[0].object->properties.set("writeByte",args[1]);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,protected_buffer,&expected,2,args,&out) == FVM_OK && passed);
    args[0].object->properties.erase("compress");
    args[0].object->properties.erase("readByte");
    args[0].object->properties.erase("writeByte");
    expected = FRE_ILLEGAL_STATE;
    data->read_end = 1;
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,protected_buffer,&expected,2,args,&out) == FVM_OK && passed);
    data->read_end = static_cast<size_t>(-1);
    CHECK(data->subscribe(*domain) == FVM_OK);
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,protected_buffer,&expected,2,args,&out) == FVM_OK && passed);
    data->unsubscribe(*domain);
    CHECK(!data->position && data->data.size() == 1 && data->data[0] == 71);
    data->data.clear();
    fvm_avm2::SharedByteArena *arena = new fvm_avm2::SharedByteArena(4096);
    fvm_avm2::Bytes shared;
    shared.push_back(71);
    size_t slot = 0;
    CHECK(arena->ready() && arena->publish(shared,false,slot) == FVM_OK);
    CHECK(data->attach_shared(*arena,slot) == FVM_OK);
    arena->release();
    arena->release();
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,protected_buffer,&expected,2,args,&out) == FVM_OK && passed);
    fvm_avm2::ByteArrayReadAccess access(*data);
    CHECK(!data->position && access.data().size() == 1 && access.data()[0] == 71);
    return true;
}


/* [GC:] EN: Route a real AIR SWF51 call through the FRE named Function in
 * the selected execution mode, checking the byte identity and native stats.
 * RU: Направить настоящий вызов SWF51 через Function FRE, проверить
 * тождество массива и статистику выбранного движка. */
bool run_guest(FVM_Context *owner, FVM_ExecutionMode mode)
{
    const std::vector<unsigned char> swf = film(51);
    FVM_Object *root = 0, *fn = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    CHECK(fvm_execution_set_mode(owner,mode,0) == FVM_OK &&
        fvm_air_load_memory(owner,FVM_AIR_51,&swf[0],swf.size()) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner,&root) == FVM_OK &&
        fvm_movieclip_advance(owner,root,1) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner,initialize,0,&extension) == FVM_OK &&
        fvm_fre_context_create(extension,0,&instance) == FVM_OK &&
        fvm_fre_context_function(instance,"methods",7,&fn) == FVM_OK);
    FVM_Value args[3], out;
    args[0] = object(fn);
    fvm_value_undefined(args+1);
    CHECK(fvm_avm2::new_byte_array(owner,3,args[2]) == FVM_OK);
    FVM_ObjectRootScope keep(owner,args[2].object);
    passed = false;
    CHECK(guest(root,Direct,args,out) == FVM_OK && passed && out.object == args[2].object);
    CHECK(matrix3d_attached(owner));
    const fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,out);
    CHECK(data && data->position == 16 && data->data.size() == 16 && data->data[14] == 0x12 && data->data[15] == 0x34);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner,&stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries));
    CHECK(protection(owner,root));
    CHECK(fvm_fre_context_dispose(instance) == FVM_OK && fvm_fre_extension_close(extension) == FVM_OK);
    return true;
}


/* EN: One exact growth test; there is no return token cost for writes.
 * RU: Точный тест роста; при записи нет стоимости токена результата. */
FREObject grow(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    passed = argc == 2 &&
        FRECallObjectMethod(argv[0],name("writeInt"),1,argv+1,&out,&exception) ==
            (short_budget ? FRE_INSUFFICIENT_MEMORY : FRE_OK) &&
        out == (short_budget ? sentinel() : 0) && exception == sentinel();
    return 0;
}


/* EN: One exact read-token test; failed token creation cannot consume bytes.
 * RU: Точный тест токена чтения; отказ его создания не потребляет байты. */
FREObject peek(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = sentinel(), exception = sentinel();
    passed = argc == 1 &&
        FRECallObjectMethod(argv[0],name("readInt"),0,0,&out,&exception) ==
            (short_budget ? FRE_INSUFFICIENT_MEMORY : FRE_OK) &&
        (short_budget ? out == sentinel() : out && out != sentinel()) && exception == sentinel();
    return passed && !short_budget ? out : 0;
}


/* [GC:] EN: Run the exact callback budget edge and inspect native data
 * after the frame is released. RU: Проверить точную границу бюджета и
 * нативное хранилище после завершения кадра FRE. */
bool budget(FVM_Context *owner, bool writing)
{
    FVM_Value args[2], out;
    CHECK(fvm_avm2::new_byte_array(owner,3,args[0]) == FVM_OK);
    FVM_ObjectRootScope root(owner,args[0].object);
    args[1] = number(0x12345678);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(owner,args[0]);
    CHECK(data);
    if (!writing)
    {
        data->data.resize(4);
        fvm_avm2::write_byte_word(data->data.begin(),4,false,0x12345678UL);
    }
    passed = false;
    CHECK(fvm_fre_invoke(owner,&passed,writing ? grow : peek,0,writing ? 2 : 1,args,&out) == FVM_OK && passed);
    CHECK(data->position == (short_budget ? 0U : 4U));
    CHECK(data->data.size() == (writing && short_budget ? 0U : 4U));
    if (!short_budget)
    {
        CHECK(fvm_avm2::read_byte_word(data->data.begin(),4,false) == 0x12345678UL);
        CHECK(writing ? out.type == FVM_VALUE_NULL : out.type == FVM_VALUE_NUMBER && out.number == 0x12345678);
    }
    return true;
}
}


/* EN: Test the actual caller modes plus numeric and text budget boundaries.
 * RU: Проверить режимы настоящих вызовов и границы бюджета чисел и строк. */
int main()
{
    FREObject out = sentinel();
    if (FRECallObjectMethod(0,name("readByte"),0,0,&out,0) != FRE_WRONG_THREAD || out != sentinel())
    {
        return 1;
    }
    for (unsigned int i = 0; i < 54; ++i)
    {
        if (i == 1 && !fvm_jit_available())
        {
            continue;
        }
        FVM_Config config;
        FVM_Runtime *runtime = 0;
        FVM_Context *owner = 0;
        if (fvm_config_init(&config) != FVM_OK)
        {
            return 1;
        }
        short_budget = (i&1U) != 0;
        if (i >= 2)
        {
            config.memory_limit_bytes = (i < 4 || i >= 10) ? 2U*(sizeof(FREObject)+sizeof(FVM_Value))+4U :
                sizeof(FREObject)+2U*sizeof(FVM_Value);
            if (i >= 6 && i < 10)
            {
                config.memory_limit_bytes = (i < 8 ? 1U : 2U)*sizeof(FREObject) +
                    2U*sizeof(FVM_Value) + 3U + (i < 8 ? 0U : 4U);
            }
            if (i >= 14)
            {
                config.memory_limit_bytes = sizeof(FREObject)+sizeof(FVM_Value)+4U;
            }
            if (i >= 16)
            {
                config.memory_limit_bytes = 3U*(sizeof(FREObject)+sizeof(FVM_Value))+
                    7U+3U+(i < 18 ? 1U : sizeof(FVM_Value));
            }
            if (i >= 20)
            {
                config.memory_limit_bytes = (i-20)%4 < 2 ?
                    2U*(sizeof(FREObject)+sizeof(FVM_Value))+(i < 24 ? 4U : 18U) :
                    sizeof(FREObject)+2U*sizeof(FVM_Value);
            }
            if (i >= 28)
            {
                config.memory_limit_bytes = 3U*sizeof(FVM_Value) + (i < 30 ?
                    sizeof(FREObject)+sizeof(FVM_Object) : 2U*sizeof(FREObject));
            }
            if (i >= 32)
            {
                config.memory_limit_bytes = i < 34 ? 6U*sizeof(FVM_Value) : sizeof(FREObject) + 2U*sizeof(FVM_Value);
            }
            if (i >= 36)
            {
                const size_t resultCells = i < 40 ? 18U : i < 42 ? 17U : 1U;
                config.memory_limit_bytes = resultCells*sizeof(FVM_Value);
                if (i >= 38)
                {
                    config.memory_limit_bytes += sizeof(FREObject)+sizeof(FVM_Value);
                }
            }
            if (i >= 44)
            {
                config.memory_limit_bytes = sizeof(FREObject)+6U*sizeof(FVM_Value);
            }
            if (i >= 46)
            {
                const size_t cells[] = {4,2,1,2};
                config.memory_limit_bytes = (i >= 52 ? 2U : 1U)*(sizeof(FREObject)+sizeof(FVM_Value)) +
                    cells[(i-46)/2]*sizeof(FVM_Value);
            }
            config.memory_limit_bytes -= short_budget ? 1U : 0U;
        }
        if (fvm_runtime_create(&config,&runtime) != FVM_OK || fvm_context_create(runtime,&owner) != FVM_OK)
        {
            return 1;
        }
        const bool ok = i < 2 ? run_guest(owner,i ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER) :
            i < 6 ? budget(owner,i < 4) : i < 10 ? utf_budget(owner,i >= 8) :
            i < 14 ? transfer_budget(owner,i < 12) : i < 16 ? codec_budget(owner) :
            i < 20 ? charset_budget(owner,i < 18) :
            i < 28 ? amf_budget(owner,(i-20)%4 < 2,i >= 24) :
            i < 32 ? date_budget(owner,i < 30) :
            i < 36 ? spatial_budget(owner,i < 34) :
            i < 44 ? matrix3d_budget(owner,(i-36)/2) :
            i < 46 ? vector_budget(owner) : sequence_budget(owner,(i-46)/2);
        fvm_context_destroy(owner);
        fvm_runtime_destroy(runtime);
        std::printf("FRE method scenario %u %s\n",i,ok ? "PASS" : "FAIL");
        if (!ok)
        {
            return 1;
        }
    }
    return 0;
}
