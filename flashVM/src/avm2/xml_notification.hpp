/* Copyright (c) 2026 bhgv
 * [GC:] EN: Inspect XML observer paths before staging mutation notifications.
 * RU: Проверить наблюдателей XML перед подготовкой уведомлений о правках.
 */
#ifndef FVM_AVM2_XML_NOTIFICATION_HPP
#define FVM_AVM2_XML_NOTIFICATION_HPP
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{

/* EN: Match the XML-only notification methods. / RU: Распознать методы уведомлений XML. */
bool xml_notification_method(const FVM_Value &);

/* EN: Report listeners on a tree node or any ancestor in its current path.
 * RU: Проверить обработчики на узле дерева и его текущих предках. */
bool xml_notifications_observed(FVM_Object &node);


/* [GC:] EN: Snapshot children into caller-rooted values if a listener can see the edit.
 * RU: Снять детей в удерживаемые вызывающим значения, если правка видна обработчику. */
FVM_Result xml_capture_notification_children(FVM_Object &, FVM_ExecutionWorkScope &,
                                             fvm_detail::vector<FVM_Value> &);
}
#endif
