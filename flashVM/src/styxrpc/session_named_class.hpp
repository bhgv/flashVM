/* Copyright (c) 2026 bhgv
 * EN: Export typed AVM2 cell leases and complete authored snapshots.
 * RU: Экспортировать аренды ячеек AVM2, и полные классовые снимки.
 */
#ifndef FVM_SESSION_NAMED_CLASS_HPP
#define FVM_SESSION_NAMED_CLASS_HPP
#include "session_named_values.hpp"


/* [GC:] EN: Publish ref on route and copy its registry token to the caller's buffer.
 * The declaring cell owns the creator fid. Other participants can reinstall a retained snapshot or write null.
 * RU: Опубликовать ref на route и скопировать жетон реестра в буфер вызывающего.
 * Fid создателя принадлежит объявляющей ячейке. Другие участники могут вернуть сохранённый снимок или записать null. */
FVM_Result fvm_named_class_token(FVM_Context *context, const FVM_NamedRoute &route,
                                 const FVM_Value &ref, unsigned char *token);


/* [GC:] EN: Resolve token to its original typed lease on the issuing process.
 * NOT_FOUND means the caller should attach an ordinary remote proxy.
 * RU: Восстановить исходную классовую аренду по token в выдавшем процессе.
 * NOT_FOUND означает, что вызывающий должен создать удалённый прокси. */
FVM_Result fvm_named_class_alias(FVM_Context *context, const FVM_NamedRoute &route,
                                 const unsigned char *token, FVM_Value *out);
/* [GC:] EN: Decode the borrowed FVMG bytes as detached, indexable data.
 * RU: Декодировать заимствованные байты FVMG как отделённые индексируемые данные. */
FVM_Result fvm_named_class_data(FVM_Context *context, const unsigned char *data, size_t size, FVM_Value *out);


/* [GC:] EN: Wrap a complete authored frame as a detached readable snapshot.
 * RU: Обернуть полный классовый кадр как читаемый отсоединённый снимок. */
FVM_Result fvm_named_class_view(FVM_Context *context, const unsigned char *frame, size_t size, FVM_Value *out);


/* EN: Copy the frame of a snapshot view. Return NOT_FOUND for other values.
 * RU: Скопировать кадр представления снимка. Для других значений вернуть NOT_FOUND. */
FVM_Result fvm_named_class_frame(const FVM_Value &value, unsigned char **frame, size_t *size);
#endif
