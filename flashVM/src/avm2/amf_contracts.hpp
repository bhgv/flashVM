/* Copyright (c) 2026 bhgv
 * EN: Bind the AMF3 interfaces to authored methods and scoped codec views.
 * RU: Связать интерфейсы AMF3 с авторскими методами и временными объектами кодека.
 */
#ifndef FVM_AVM2_AMF_CONTRACTS_HPP
#define FVM_AVM2_AMF_CONTRACTS_HPP
#include "names.hpp"

struct FVM_AVM2Movie;

namespace fvm_avm2
{
class Activation;
class Script;
struct TraitKey;
struct Linker;
struct ByteArray;
struct AmfStream
{
    ByteArray &bytes; /* Shared cursor and bounded staging buffer. */
    void *codec;      /* Active Reader or Writer. */
    unsigned int depth; /* Nesting of the object that exposes this view. */
    FVM_Result (*object)(AmfStream &, const FVM_Value *, FVM_Value &); /* Nested AMF value. */
};


enum AmfInterface
{
    AmfOutputContract = 1,   /* IDynamicPropertyOutput. */
    AmfWriterContract = 2,   /* IDynamicPropertyWriter. */
    AmfExternalContract = 4  /* IExternalizable. */
};

/* EN: Track which declared AMF contract an authored class implements.
 * RU: Отслеживать объявленные интерфейсы AMF авторского класса. */
unsigned int amf_contract(GlobalNative);
bool amf_implements(FVM_Context *, const FVM_Value &, Type);
FVM_Result bind_amf_contracts(Linker &, size_t);
void link_amf_namespace(FVM_AVM2Movie &, const FVM_Value &, size_t);
bool amf_alias(const FVM_AVM2Movie &, unsigned int, const TraitKey &);
bool amf_dynamic_output_key(const FVM_AVM2Movie &, size_t, const FVM_Value &);

/* [GC:] EN: Read or install the per-domain dynamic property writer.
 * RU: Прочитать или установить обработчик динамических полей домена. */
FVM_Value dynamic_property_writer(const FVM_Object &);
FVM_Result set_dynamic_property_writer(FVM_Object &, const FVM_Value &);

/* [GC:] EN: Collect the dynamic fields requested by a registered writer.
 * RU: Собрать динамические поля, указанные зарегистрированным обработчиком. */
FVM_Result collect_amf_properties(Script &, const FVM_Value &, const FVM_Value &,
                                  size_t, unsigned int, FVM_Value &, size_t &);
FVM_Result external_alias(Script &, const FVM_Value &, FVM_Value &);
FVM_Result new_external_value(Script &, const FVM_Value &, size_t, unsigned int, FVM_Value &);
FVM_Result call_external_method(Script &, const FVM_Value &, AmfStream &, bool, size_t, unsigned int);
size_t amf_stream_arity(GlobalNative, const FVM_Value &);
FVM_Result read_amf_stream(FVM_Object &, GlobalNative, const FVM_Value &, FVM_Value &);
FVM_Result write_amf_stream(Activation &, FVM_Object &, const FVM_Value &, const FVM_Value &);
FVM_Result call_amf_stream(Activation &, FVM_Object &, GlobalNative, const FVM_Value &,
                           size_t, const FVM_Value *, FVM_Value &);
FVM_Result add_amf_property(Activation &, FVM_Object &, size_t, const FVM_Value *, FVM_Value &);
}
#endif
