/* Copyright (c) 2026 bhgv
 * EN: Track admitted SWF 9 timeline tags and SymbolClass records during decoding.
 * RU: Учитывать допустимые теги шкалы SWF 9 и записи SymbolClass при декодировании.
 */
#ifndef FVM_SWF_AVM2_PROFILE_HPP
#define FVM_SWF_AVM2_PROFILE_HPP
#include "../avm2/initializer.hpp"


/* EN: Collect validated root-level classes and dictionary characters before ABC linking.
 * RU: Собрать проверенные классы и символы корневого словаря до связывания ABC. */
struct FVM_SWFAVM2Profile
{
    fvm_detail::map<unsigned long, unsigned int> characters; /* Authored ID to its defining tag. */
    fvm_detail::vector<FVM_AVM2SymbolSource> symbols;          /* Borrowed class records in tag order. */


    /* EN: Check tag and nested controls; retain declarations within the remaining memory limit.
     * RU: Проверить тег и вложенные действия, сохраняя объявления в пределах лимита памяти. */
    FVM_Result accept(unsigned int tag, const unsigned char *data, size_t size,
                      unsigned int frame, size_t blocks, size_t &limit);
};
#endif
