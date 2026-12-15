/* Copyright (c) 2026 bhgv
 * EN: Resolve Player 9 Proxy overrides and dispatch dynamic AVM2 operations.
 * RU: Разрешать методы Proxy Player 9 и вызывать их для динамических операций AVM2.
 */
#ifndef FVM_AVM2_PROXY_HPP
#define FVM_AVM2_PROXY_HPP
#include "names.hpp"
#include "xml_names.hpp"

struct FVM_AVM2Movie;

namespace fvm_avm2
{
class Activation;
struct ClassMember;
struct Linker;
struct Property;
struct TraitKey;

/* EN: Identify an authored base with data storage independent of display state.
 * RU: Распознать авторскую базу с данными, независимыми от состояния сцены. */
bool ordinary_base(GlobalNative);
bool proxy_instance(FVM_Context *, const FVM_Value &);
bool proxy_receiver(const FVM_AVM2Movie &, const FVM_Value &);

/* EN: Check an override against Proxy's intrinsic trait using the linked QName.
 * RU: Проверить переопределение встроенного метода Proxy по связанному QName. */
FVM_Result check_proxy_override(Linker &, const TraitKey &, const ClassMember &);

/* EN: Recognize the linked spelling of an intrinsic Proxy trait.
 * RU: Распознать связанное имя встроенного метода Proxy. */
bool proxy_trait(const FVM_AVM2Movie &, const Property &);


enum ProxyHook
{
    ProxyGet,         /* getProperty. */
    ProxySet,         /* setProperty. */
    ProxyCall,        /* callProperty. */
    ProxyDelete,      /* deleteProperty. */
    ProxyHas,         /* hasProperty. */
    ProxyDescendants, /* getDescendants. */
    ProxyNextIndex,   /* nextNameIndex. */
    ProxyNextName,    /* nextName. */
    ProxyNextValue,   /* nextValue. */
    ProxyAttribute,   /* isAttribute. */
    ProxyNoHook       /* The name denotes no intrinsic Proxy trait. */
};

/* [GC:] EN: Dispatch a verified Proxy hook through the active frame's work and roots.
 * RU: Вызвать проверенный метод Proxy с бюджетом и корнями активного кадра. */
class ProxyOperation
{
    Activation &frame_; /* Borrowed frame, including the rooted receiver and operands. */

  public:
    /* EN: Borrow frame for one hook. / RU: Использовать frame на время вызова. */
    explicit ProxyOperation(Activation &frame) : frame_(frame) {}

    /* EN: Pass a static property as QName, with trailing args to its override.
     * RU: Передать статическое имя в виде QName и оставшиеся args переопределению. */
    FVM_Result property(const FVM_Value &, ProxyHook, const Property &, size_t, const FVM_Value *, FVM_Value &);

    /* [GC:] EN: Pass an explicit qualified name, preserving its attribute flag and wildcard URI.
     * RU: Передать полное имя с признаком атрибута и подстановочным URI. */
    FVM_Result qualified(const FVM_Value &, ProxyHook, const XmlName &, size_t, const FVM_Value *, FVM_Value &);

    /* EN: Pass a runtime key or enumeration index, with extra operands if present.
     * RU: Передать динамическое имя или индекс перебора с дополнительными операндами. */
    FVM_Result call(const FVM_Value &, ProxyHook, const FVM_Value &, size_t, const FVM_Value *, FVM_Value &);

    /* EN: Invoke a qualified native base trait if binding names one.
     * RU: Вызвать квалифицированный метод нативной базы, если его задаёт binding. */
    FVM_Result base_call(const FVM_Value &, const Property &, size_t, const FVM_Value *, FVM_Value &);
};
}
#endif
