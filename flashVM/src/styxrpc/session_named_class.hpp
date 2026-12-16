/* Copyright (c) 2026 bhgv
 * EN: Export typed AVM2 cell leases while keeping authored values in the issuing process.
 * RU: Экспортировать аренды ячеек AVM2, удерживая классовые значения у владельца.
 */
#ifndef FVM_SESSION_NAMED_CLASS_HPP
#define FVM_SESSION_NAMED_CLASS_HPP
#include "session_named_values.hpp"


/* [GC:] EN: Publish ref on route and copy its registry token to the caller's buffer.
 * The declaring cell owns the creator fid. Other participants can write null.
 * RU: Опубликовать ref на route и скопировать жетон реестра в буфер вызывающего.
 * Fid создателя принадлежит объявляющей ячейке. Другие участники могут записать null. */
FVM_Result fvm_named_class_token(FVM_Context *context, const FVM_NamedRoute &route,
                                 const FVM_Value &ref, unsigned char *token);


/* [GC:] EN: Resolve token to its original typed lease on the issuing process.
 * NOT_FOUND means the caller should attach an ordinary remote proxy.
 * RU: Восстановить исходную классовую аренду по token в выдавшем процессе.
 * NOT_FOUND означает, что вызывающий должен создать удалённый прокси. */
FVM_Result fvm_named_class_alias(FVM_Context *context, const FVM_NamedRoute &route,
                                 const unsigned char *token, FVM_Value *out);
#endif
