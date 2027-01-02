/* Copyright (c) 2026 bhgv
 * EN: Shared source-built AVM2 guest for both local and remote callback tests.
 * RU: Общий AVM2-гость из исходников для тестов местных и удалённых функций.
 */
#ifndef FVM_TEST_NATIVE_MODULE_GUEST_HPP
#define FVM_TEST_NATIVE_MODULE_GUEST_HPP
#include "../avm2_fixture.hpp"
#include "../../src/avm2/bound_method.hpp"
#include "../../src/avm2/domain_resource.hpp"
#include "../../src/avm2/host_bindings.hpp"
#include "../../src/core/execution_work_scope.hpp"


namespace
{
using namespace avm2_test;
using namespace fvm_avm2;

enum Method
{
    Direct=1, StaticCall, StaticApply, LateCall, LateApply, TypeOf, IsFunction,
    Length, LateLength, LateOne, NewRegex, ReadData, WriteData, WriteComputed, ExtensionCall, End
};
enum Name
{
    CallKey=1, ApplyKey, LengthKey, FunctionKey, RegExpKey, DataKey, FirstTrait, LateKey=FirstTrait+End-1, ExtensionsKey,
    PackageString=LateKey, ExtensionsString=PackageString+1
};
const unsigned char counts[] = {0,3,3,3,4,4,1,1,1,2,3,2,1,2,3,3}; /* Argument counts / Число аргументов. */


/* EN: Source-only ABC exercises direct call, fixed and computed members,
 * runtime type and length; no SDK or prebuilt SWF.
 * RU: ABC из исходника проверяет прямой вызов, обычные и вычисляемые члены,
 * тип и length; без SDK или готового SWF. */
Bytes film(unsigned char version)
{
    const char *names[] = {"call","apply","length","Function","RegExp","actionScriptData","direct","staticCall",
        "staticApply","lateCall","lateApply","typeOf","isFunction","lengthOf","lateLength","lateOne","newRegex",
        "readData","writeData","writeComputed","extensionCall","flashvm","Extensions"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,ExtensionsString+1};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i=0;i<sizeof(names)/sizeof(*names);++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[] = {3,0x16,0,0x16,PackageString,2,1,1,ExtensionsKey+1};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i=1;i<LateKey;++i)
    {
        const unsigned char key[] = {7,1,i};
        abc.insert(abc.end(),key,key+sizeof(key));
    }
    const unsigned char late[] = {0x1b,1};
    abc.insert(abc.end(),late,late+sizeof(late));
    const unsigned char extension[] = {7,2,ExtensionsString};
    abc.insert(abc.end(),extension,extension+sizeof(extension));
    abc.push_back(End);
    for (size_t i=0;i<End;++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i=1;i<End;++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(FirstTrait+i-1),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char direct[] = {0xd1,0xd2,0xd3,0x41,1,0x48};
    const unsigned char call[] = {0xd1,0xd2,0xd3,0x46,CallKey,2,0x48};
    const unsigned char apply[] = {0xd1,0xd2,0xd3,0x46,ApplyKey,2,0x48};
    const unsigned char lateCall[] = {0xd1,0xd2,0xd3,0x62,4,0x46,LateKey,2,0x48};
    const unsigned char lateApply[] = {0xd1,0xd2,0xd3,0x62,4,0x46,LateKey,2,0x48};
    const unsigned char typeOf[] = {0xd1,0x95,0x48};
    const unsigned char isFunction[] = {0xd1,0xb2,FunctionKey,0x48};
    const unsigned char length[] = {0xd1,0x66,LengthKey,0x48};
    const unsigned char lateLength[] = {0xd1,0xd2,0x66,LateKey,0x48};
    const unsigned char lateOne[] = {0xd1,0xd2,0xd3,0x46,LateKey,1,0x48};
    const unsigned char newRegex[] = {0x60,RegExpKey,0xd1,0xd2,0x42,2,0x48};
    const unsigned char readData[] = {0xd1,0x66,DataKey,0x48};
    const unsigned char writeData[] = {0xd1,0xd2,0x61,DataKey,0x47};
    const unsigned char writeComputed[] = {0xd1,0xd2,0xd3,0x61,LateKey,0x47};
    const unsigned char extensionCall[] = {0x60,ExtensionsKey,0xd1,0x66,LateKey,0xd2,0xd3,0x46,LateKey,1,0x48};
    const unsigned char *code[] = {direct,call,apply,lateCall,lateApply,typeOf,isFunction,length,lateLength,lateOne,newRegex,
        readData,writeData,writeComputed,extensionCall};
    const size_t sizes[] = {sizeof(direct),sizeof(call),sizeof(apply),sizeof(lateCall),
        sizeof(lateApply),sizeof(typeOf),sizeof(isFunction),sizeof(length),sizeof(lateLength),sizeof(lateOne),sizeof(newRegex),
        sizeof(readData),sizeof(writeData),sizeof(writeComputed),sizeof(extensionCall)};
    for (unsigned char i=1;i<End;++i)
    {
        body(abc,i,5,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}


/* [GC:] EN: Enter the verified method from an owner root, sharing a work scope.
 * RU: Войти в проверенный метод из корня владельца с общим бюджетом работы. */
FVM_Result guest(FVM_Object *clip, Method method, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan=fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size()!=1 || plan->entries[0].state.values.size()!=End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[method].object,receiver,
        counts[method],args,1024*1024,0,work,out);
}
}
#endif
