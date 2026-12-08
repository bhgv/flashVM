/* Copyright (c) 2026 bhgv
 * EN: Construct a matching SWD bundle for the IDE's private, marked AVM1 movie.
 * RU: Собирать согласованный SWD для частного ролика AVM1 с метками IDE.
 */
#ifndef FVM_PAIRED_MOVIE_SYMBOLS_HPP
#define FVM_PAIRED_MOVIE_SYMBOLS_HPP
#include "../details/vector.hpp"

#define FVM_PAIRED_SOURCE_MANIFEST_MAX (2U * 1024U * 1024U) /* Hex of a frozen scene's source bytes. */


/* EN: Read copied "unit hex-source" rows and valid AVM1 marks. On success
 * attach a DebugID to the private FWS and return SWD bytes. Empty or absent
 * source leaves the movie usable in bytecode mode.
 * RU: Прочитать строки "номер hex-исходника" и метки AVM1. При успехе добавить
 * DebugID частному FWS и вернуть SWD. Пустой исходник допускает отладку по байткоду. */
bool fvm_paired_movie_symbols(fvm_detail::vector<unsigned char> &movie,
    const char *manifest, size_t size, fvm_detail::vector<unsigned char> &symbols);

#endif
