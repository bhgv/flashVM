/* Copyright (c) 2026 bhgv
 * EN: Constant-pool entries needed by the eager initializer profile.
 * RU: Константы, используемые немедленными инициализаторами.
 */
#ifndef FVM_AVM2_CONSTANTS_HPP
#define FVM_AVM2_CONSTANTS_HPP
#include "initializer.hpp"
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Decode the pools once per ABC. Strings borrow data.
 * RU: Декодировать пулы один раз на блок ABC. Строки заимствуют data. */
struct Constants
{
    fvm_detail::vector<FVM_Value> integers; /* Int32 values, stored as exact Numbers. */
    fvm_detail::vector<FVM_Value> uints;    /* UInt32 values, stored as exact Numbers. */
    fvm_detail::vector<FVM_Value> doubles;  /* Number values, including NaN and infinities. */
    fvm_detail::vector<FVM_Value> strings;  /* Counted literals. */
    Names names;                            /* Static qualified names and namespace sets. */
};


/* EN: Read reachable pool entries inside validated layout and budget.
 * RU: Прочитать используемые пулы в проверенных границах layout и пределах бюджета. */
FVM_Result read_constants(const unsigned char *data, size_t size, const FVM_ABCLayout &layout,
                          size_t &limit, Constants &out);



/* EN: Resolve a default value's constant pool index and kind into out.
 * RU: Разрешить индекс и вид значения по умолчанию и записать его в out. */
FVM_Result constant_value(const Constants &constants, unsigned int kind, unsigned long index, FVM_Value &out, bool &namespace_literal);
}
#endif
