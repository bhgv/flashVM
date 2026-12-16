/* Copyright (c) 2026 bhgv
 * EN: Expose revisioned class-cell offers on the appropriate named Ref leases.
 * RU: Предоставлять предложения с ревизией для подходящих аренд Ref.
 */
#ifndef FVM_SESSION_NAMED_OFFERS_HPP
#define FVM_SESSION_NAMED_OFFERS_HPP
#include "flashvm/value.h"

struct FVM_NamedCell;


/* [GC:] EN: Borrow the root proxy through a rooted imported named Ref.
 * RU: Заимствовать корневой прокси через удерживаемую принятую Ref. */
FVM_NamedCell *fvm_named_offer_cell(const FVM_Object &ref);


/* [GC:] EN: Install offer on the imported proxy, or receive and commit on its issuer.
 * RU: Установить offer на принятой ссылке либо приём и запись у создателя. */
FVM_Result fvm_named_peer_offer_methods(FVM_Context *context, FVM_Object *ref);
FVM_Result fvm_named_owner_offer_methods(FVM_Context *context, FVM_Object *ref);

#endif
