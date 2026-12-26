/* Copyright (c) 2026 bhgv
 * [GC:] EN: Borrow managed CFF catalog entries on the VM owner thread.
 * RU: Заимствовать управляемые записи CFF в потоке владельца VM.
 */
#ifndef FVM_AVM2_FONT_LOOKUP_HPP
#define FVM_AVM2_FONT_LOOKUP_HPP
#include "font.hpp"

namespace fvm_avm2
{


/* EN: Borrow the active movie's CFF catalog or null, without allocations.
 * RU: Заимствовать каталог CFF фильма или null, без выделения памяти. */
FVM_Object *cff_catalog(const FVM_AVM2Movie &movie);


/* EN: Test whether a borrowed face has the internal CFF marker.
 * RU: Проверить внутреннюю метку CFF заимствованного шрифта. */
bool cff_face(FVM_Object *face);
}
#endif
