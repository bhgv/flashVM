/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original ABC exercises compression in mixed-version domains, including captured methods.
 * RU: Собственный ABC проверяет сжатие в доменах разных версий, включая захваченные методы.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/builtin_version.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/domain_memory.hpp"
#include "../src/avm2/library_values.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstring>
#include <fstream>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "ByteArray compression:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;


/* EN: Closure slots in each declaring movie.
 * RU: Слоты замыканий в каждом фильме объявления. */
enum Closure
{
    Compress = 1, Uncompress, Deflate, Inflate, SelectCompress, SelectUncompress,
    ReadDeflate, ReadCompress, Invoke, InvokeSelector, Has, In, Write,
    Constant, HasConstant, Lookup, End
};


/* EN: Build independent ABC; lookup of the algorithm class is deliberately dynamic.
 * RU: Собрать независимый ABC; поиск класса алгоритмов намеренно динамический. */
Bytes film(unsigned char version)
{
    using avm2_test::string;
    using avm2_test::body;
    const unsigned char prefix[] = {16,0,46,0,0,0,0,13+End-1};
    Bytes abc(prefix,prefix+sizeof(prefix));
    const char *names[] = {"compress","uncompress","deflate","inflate","hasOwnProperty",
        "LZMA","getDefinitionByName","flash.utils","flash.utils::CompressionAlgorithm",
        "ZLIB","DEFLATE","unused"};
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        string(abc,names[i]);
    }
    for (unsigned int i = 1; i < End; ++i)
    {
        char label[32];
        std::sprintf(label,"closure%u",i);
        string(abc,label);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,8,0,13+End-1};
    abc.insert(abc.end(),namespaces,namespaces+sizeof(namespaces));
    for (unsigned char i = 1; i < 13+End-1; ++i)
    {
        const unsigned char qname[] = {7,static_cast<unsigned char>(i == 7 ? 2 : 1),i};
        abc.insert(abc.end(),qname,qname+sizeof(qname));
    }
    abc.push_back(End);
    const unsigned char args[] = {0,1,1,1,1,2,2,1,1,1,2,1,1,2,1,1,0};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(args[i]);
        abc.insert(abc.end(),args[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(12+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char code[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    body(abc,0,2,1,0,1,&init[0],init.size());
    for (unsigned char i = Compress; i <= Inflate; ++i)
    {
        const unsigned char code[] = {0xd1,0x4f,i,0,0x47};
        body(abc,i,1,2,1,1,code,sizeof(code));
    }
    const unsigned char select_c[] = {0xd1,0xd2,0x4f,1,1,0x47};
    const unsigned char select_u[] = {0xd1,0xd2,0x4f,2,1,0x47};
    const unsigned char read_d[] = {0xd1,0x66,3,0x48};
    const unsigned char read_c[] = {0xd1,0x66,1,0x48};
    const unsigned char invoke[] = {0xd1,0x20,0x41,0,0x48};
    const unsigned char selector[] = {0xd1,0x20,0xd2,0x41,1,0x48};
    const unsigned char has[] = {0xd1,0x2c,3,0x46,5,1,0x48};
    const unsigned char in[] = {0x2c,3,0xd1,0xb4,0x48};
    const unsigned char write[] = {0xd1,0xd2,0x61,3,0x47};
    const unsigned char constant[] = {0xd1,0x66,6,0x48};
    const unsigned char has_constant[] = {0xd1,0x2c,6,0x46,5,1,0x48};
    const unsigned char lookup[] = {0x5d,7,0x2c,9,0x46,7,1,0x48};
    body(abc,SelectCompress,2,3,1,1,select_c,sizeof(select_c));
    body(abc,SelectUncompress,2,3,1,1,select_u,sizeof(select_u));
    body(abc,ReadDeflate,1,2,1,1,read_d,sizeof(read_d));
    body(abc,ReadCompress,1,2,1,1,read_c,sizeof(read_c));
    body(abc,Invoke,2,2,1,1,invoke,sizeof(invoke));
    body(abc,InvokeSelector,3,3,1,1,selector,sizeof(selector));
    body(abc,Has,2,2,1,1,has,sizeof(has));
    body(abc,In,2,2,1,1,in,sizeof(in));
    body(abc,Write,2,3,1,1,write,sizeof(write));
    body(abc,Constant,1,2,1,1,constant,sizeof(constant));
    body(abc,HasConstant,2,2,1,1,has_constant,sizeof(has_constant));
    body(abc,Lookup,2,1,1,1,lookup,sizeof(lookup));
    return avm2_test::movie(abc,0,false,version);
}


/* [GC:] EN: Invoke a rooted closure in its declaring plan, not the receiver's domain.
 * RU: Вызвать удерживаемое замыкание в плане объявления, не домене получателя. */
FVM_Result call(FVM_Object *clip, Closure method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[method].object,
        receiver,count,args,1024*1024,0,work,out);
}


/* EN: Confirm guest errorID and clear exception.
 * RU: Проверить errorID гостя и очистить исключение. */
bool fault(FVM_Context *context, FVM_Result status, int expected)
{
    FVM_Value error, id;
    CHECK(status == FVM_EXCEPTION && fvm_exception_get(context,&error) == FVM_OK &&
        error.type == FVM_VALUE_OBJECT && fvm_object_get(context,error.object,"errorID",&id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == expected);
    CHECK(fvm_exception_clear(context) == FVM_OK);
    return true;
}


/* EN: Store an independent test vector; deliberately use nonzero cursor and little endian.
 * RU: Записать независимый контрольный набор; намеренно использовать ненулевую позицию и little endian. */
void load(ByteArray &bytes, const unsigned char *data, size_t size)
{
    bytes.data.assign(data,data+size);
    bytes.position = 2;
    bytes.little = true;
}


/* EN: Compare full buffer and position without reading through the codec under test.
 * RU: Сравнить весь буфер и позицию без чтения испытуемым кодеком. */
bool same(const ByteArray &bytes,const unsigned char *data,size_t size,size_t position)
{
    return bytes.data.size() == size && bytes.position == position && bytes.little &&
        (!size || std::memcmp(bytes.data.begin(),data,size) == 0);
}


/* EN: Decode independent Python zlib/liblzma fixtures, then check our own round trip.
 * RU: Декодировать независимые наборы Python zlib/liblzma, затем проверить собственный цикл. */
bool codecs(FVM_Object *clip, const FVM_Value &value, ByteArray &bytes, const char *export_path)
{
    const unsigned char raw[] = {
        0x73,0xcb,0x49,0x2c,0xce,0x08,0xf3,0xb5,0x52,0xf0,0x89,0xf2,0x75,0x54,0x48,0xcc,
        0x4b,0x51,0x28,0x4a,0x2c,0x57,0x70,0x71,0x75,0xf3,0x71,0x0c,0x71,0xd5,0x53,0x60,
        0x60,0x64,0x62,0x66,0x61,0x65,0x63,0xe7,0xe0,0xe4,0xe2,0xe6,0xe1,0xe5,0xe3,0x17,
        0x10,0x14,0x12,0x16,0x11,0x15,0x13,0x97,0x90,0x94,0x92,0x96,0x91,0x95,0x93,0xd7,
        0xa7,0x10,0,0
    };
    const unsigned char alone[] = {
        0x5d,0,0,0x80,0,0x7f,0,0,0,0,0,0,0,0,0x23,0x1b,0x08,0x27,0x66,0xb0,0x15,0x1e,0,
        0x16,0x59,0x08,0xec,0xa4,0xa8,0x35,0x77,0xc9,0x6e,0xf6,0x74,0x7f,0xb2,0xb1,0x2a,
        0x92,0xfa,0xb3,0x7e,0x9c,0x63,0xeb,0x91,0xe2,0x80,0xc9,0x70,0xb9,0x07,0x25,0xdf,
        0x62,0,0xc8,0x4f,0x67,0xc6,0x70,0x17,0x7e,0xfa,0x85,0x12,0x8c,0x76,0xd0,0xb7,
        0x96,0x0e,0xdc,0x01,0x75,0xb2,0x4a,0x7e,0x6a,0x19,0x30,0xbf,0xff,0xff,0x75,0x74,0,0
    };
    unsigned char plain[127];
    std::memcpy(plain,"FlashVM: LZMA and raw DEFLATE. ",31);
    for (unsigned char i = 0; i < 32; ++i)
    {
        plain[31+i] = i;
    }
    std::memset(plain+63,'/',64);
    FVM_Value args[2], out;
    args[0] = value;
    load(bytes,raw,sizeof(raw));
    CHECK(call(clip,Inflate,1,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    CHECK(call(clip,Deflate,1,args,out) == FVM_OK && bytes.position == bytes.data.size());
    CHECK(call(clip,Inflate,1,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    fvm_value_string(&args[1],"lzma");
    load(bytes,alone,sizeof(alone));
    CHECK(call(clip,SelectUncompress,2,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    CHECK(call(clip,SelectCompress,2,args,out) == FVM_OK && bytes.position == bytes.data.size() &&
        read_byte_word(bytes.data.begin()+5,8,true) == sizeof(plain));
    if (export_path)
    {
        std::ofstream output(export_path,std::ios::binary);
        output.write(reinterpret_cast<const char *>(bytes.data.begin()),bytes.data.size());
        CHECK(output.good());
    }
    CHECK(call(clip,SelectUncompress,2,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    load(bytes,alone,sizeof(alone)-1);
    CHECK(fault(clip->owner,call(clip,SelectUncompress,2,args,out),2058) &&
        same(bytes,alone,sizeof(alone)-1,2));
    unsigned char bad[sizeof(alone)];
    std::memcpy(bad,alone,sizeof(bad));
    std::memset(bad+5,0xff,8);
    load(bytes,bad,sizeof(bad));
    CHECK(fault(clip->owner,call(clip,SelectUncompress,2,args,out),2058) && same(bytes,bad,sizeof(bad),2));
    bad[5] = 0;
    bad[12] = 1;
    load(bytes,bad,sizeof(bad));
    CHECK(call(clip,SelectUncompress,2,args,out) == FVM_OUT_OF_MEMORY && same(bytes,bad,sizeof(bad),2));
    load(bytes,plain,sizeof(plain));
    fvm_value_string(&args[1],"unknown");
    CHECK(fault(clip->owner,call(clip,SelectCompress,2,args,out),2008) && same(bytes,plain,sizeof(plain),2));
    fvm_value_undefined(&args[1]);
    CHECK(fault(clip->owner,call(clip,SelectCompress,2,args,out),1507) && same(bytes,plain,sizeof(plain),2));
    load(bytes,plain,sizeof(plain));
    fvm_value_string(&args[1],"deflate");
    CHECK(call(clip,SelectCompress,2,args,out) == FVM_OK &&
        call(clip,SelectUncompress,2,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    fvm_value_string(&args[1],"zlib");
    CHECK(call(clip,SelectCompress,2,args,out) == FVM_OK &&
        call(clip,Uncompress,1,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    load(bytes,raw,sizeof(raw)-1);
    CHECK(fault(clip->owner,call(clip,Inflate,1,args,out),2058) && same(bytes,raw,sizeof(raw)-1,2));
    unsigned char trailing[sizeof(raw)+1];
    std::memcpy(trailing,raw,sizeof(raw));
    trailing[sizeof(raw)] = 0;
    load(bytes,trailing,sizeof(trailing));
    CHECK(fault(clip->owner,call(clip,Inflate,1,args,out),2058) && same(bytes,trailing,sizeof(trailing),2));
    return true;
}


/* [GC:] EN: Ensure compression cannot break a live ApplicationDomain memory subscription.
 * RU: Убедиться, что сжатие не нарушает активную подписку памяти ApplicationDomain. */
bool subscribed(FVM_Object *clip, const FVM_Value &value, ByteArray &bytes)
{
    FVM_Context *context = clip->owner;
    FVM_Value domain, args[2], out;
    CHECK(new_library_value(context,NativeApplicationDomain,domain) == FVM_OK);
    FVM_ObjectRootScope root(context,domain.object);
    unsigned char plain[MinDomainMemory] = {0};
    load(bytes,plain,sizeof(plain));
    CHECK(set_domain_memory(*domain.object,value) == FVM_OK && bytes.domain_subscribed());
    args[0] = value;
    fvm_value_string(&args[1],"lzma");
    CHECK(fault(context,call(clip,SelectCompress,2,args,out),1506) && same(bytes,plain,sizeof(plain),2));
    CHECK(fault(context,call(clip,Deflate,1,args,out),1506) && same(bytes,plain,sizeof(plain),2));
    FVM_Value empty;
    fvm_value_undefined(&empty);
    empty.type = FVM_VALUE_NULL;
    CHECK(set_domain_memory(*domain.object,empty) == FVM_OK && !bytes.domain_subscribed() &&
        call(clip,SelectCompress,2,args,out) == FVM_OK && bytes.data.size() < sizeof(plain) &&
        call(clip,SelectUncompress,2,args,out) == FVM_OK && same(bytes,plain,sizeof(plain),0));
    return true;
}


/* EN: Check both version gates, class reflection and captured call denial.
 * RU: Проверить оба версионных допуска, рефлексию класса и запрет захваченных вызовов. */
bool versions(FVM_Object *old, FVM_Object *middle, FVM_Object *previous, FVM_Object *modern,
              const FVM_Value &value, ByteArray &bytes)
{
    FVM_Context *context = modern->owner;
    FVM_Value args[2], out, method;
    args[0] = value;
    fvm_value_string(&args[1],"lzma");
    CHECK(call(old,Has,1,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(call(old,In,1,args,out) == FVM_OK && !out.boolean);
    CHECK(fault(context,call(old,ReadDeflate,1,args,out),1069));
    CHECK(fault(context,call(old,Deflate,1,args,out),1069));
    CHECK(fault(context,call(old,Write,2,args,out),1056));
    CHECK(call(middle,Has,1,args,out) == FVM_OK && out.boolean);
    CHECK(call(middle,In,1,args,out) == FVM_OK && out.boolean);
    CHECK(fault(context,call(middle,Write,2,args,out),1074));
    CHECK(fault(context,call(previous,SelectCompress,2,args,out),1063));
    CHECK(call(modern,ReadDeflate,1,args,method) == FVM_OK && method.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope retained(context,method.object);
    args[0] = method;
    CHECK(fault(context,call(old,Invoke,1,args,out),1069));
    CHECK(call(middle,Invoke,1,args,out) == FVM_OK && bytes.position == bytes.data.size());
    args[0] = value;
    CHECK(call(middle,Inflate,1,args,out) == FVM_OK && bytes.position == 0);
    CHECK(call(modern,ReadCompress,1,args,method) == FVM_OK && method.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope retained_selector(context,method.object);
    args[0] = method;
    CHECK(fault(context,call(previous,InvokeSelector,2,args,out),1063));
    FVM_Value klass;
    CHECK(call(modern,Lookup,0,0,klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope retained_class(context,klass.object);
    args[0] = klass;
    CHECK(call(modern,Constant,1,args,out) == FVM_OK && out.type == FVM_VALUE_STRING &&
        std::strcmp(out.string,"lzma") == 0);
    CHECK(call(modern,HasConstant,1,args,out) == FVM_OK && out.boolean);
    CHECK(call(previous,HasConstant,1,args,out) == FVM_OK && !out.boolean);
    CHECK(fault(context,call(previous,Constant,1,args,out),1069));
    return true;
}


/* EN: Load isolated declaring plans in one context. Pin children until checks finish.
 * RU: Загрузить раздельные планы объявления в одном контексте; удерживать дочерние фильмы. */
bool run(FVM_Context *context, FVM_AVM2ApiProfile profile, const char *export_path)
{
    const unsigned char versions_to_load[] = {9,10,16,17};
    FVM_Object *clips[4] = {0,0,0,0};
    for (size_t i = 0; i < 4; ++i)
    {
        const Bytes image = film(versions_to_load[i]);
        if (!i)
        {
            CHECK(fvm_load_memory(context,&image[0],image.size()) == FVM_OK &&
                fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&clips[i]) == FVM_OK);
        }
        else
        {
            CHECK(fvm_movieclip_load_swf(context,&image[0],image.size(),"compression",&clips[i]) == FVM_OK &&
                fvm_gc_pin(context,clips[i]) == FVM_OK);
        }
        CHECK(fvm_movieclip_advance(context,clips[i],1) == FVM_OK);
    }
    FVM_Value value;
    CHECK(new_byte_array(context,3,value) == FVM_OK);
    FVM_ObjectRootScope root(context,value.object);
    ByteArray *bytes = byte_array(context,value);
    CHECK(bytes);
    const unsigned char sample[] = {1,2,3,4,0,255};
    load(*bytes,sample,sizeof(sample));
    FVM_Value out;
    CHECK(call(clips[0],Compress,1,&value,out) == FVM_OK &&
        call(clips[0],Uncompress,1,&value,out) == FVM_OK && same(*bytes,sample,sizeof(sample),0));
    if (profile == FVM_AVM2_API_AUTO)
    {
        CHECK(versions(clips[0],clips[1],clips[2],clips[3],value,*bytes) &&
            same(*bytes,sample,sizeof(sample),0) && codecs(clips[3],value,*bytes,export_path) &&
            subscribed(clips[3],value,*bytes));
    }
    else
    {
        FVM_Value args[2], klass;
        args[0] = value;
        fvm_value_string(&args[1],"lzma");
        CHECK(fault(context,call(clips[3],SelectCompress,2,args,out),1063) &&
            same(*bytes,sample,sizeof(sample),0) &&
            call(clips[3],Deflate,1,args,out) == FVM_OK &&
            call(clips[3],Inflate,1,args,out) == FVM_OK && same(*bytes,sample,sizeof(sample),0) &&
            call(clips[3],Lookup,0,0,klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
        FVM_ObjectRootScope class_root(context,klass.object);
        CHECK(call(clips[3],HasConstant,1,&klass,out) == FVM_OK && !out.boolean &&
            fault(context,call(clips[3],Constant,1,&klass,out),1069));
    }
    CHECK(fvm_gc_collect(context,0) == FVM_OK);
    for (size_t i = 1; i < 4; ++i)
    {
        CHECK(fvm_gc_unpin(context,clips[i]) == FVM_OK);
    }
    return true;
}
}


/* EN: Exercise both available execution paths; optional argv[1] exports encoded bytes to an oracle.
 * RU: Проверить оба доступных режима; необязательный argv[1] сохраняет сжатые байты для oracle. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config,&runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok = true;
    for (size_t i = 0; i < 2 && ok; ++i)
    {
        if (i && !fvm_jit_available())
        {
            break;
        }
        const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_3};
        for (size_t j = 0; j < 2 && ok; ++j)
        {
            FVM_Context *context = 0;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            const bool passed = fvm_context_create(runtime,&context) == FVM_OK &&
                fvm_context_set_avm2_api_profile(context,profiles[j]) == FVM_OK &&
                fvm_execution_set_mode(context,modes[i],0) == FVM_OK &&
                fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                run(context,profiles[j],argc > 1 ? argv[1] : 0) &&
                fvm_execution_get_stats(context,&stats) == FVM_OK &&
                (i ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
            std::printf("ByteArray compression mode %d profile %d: %s\n",modes[i],profiles[j],passed ? "PASS" : "FAIL");
            fvm_context_destroy(context);
            ok = passed;
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
