/* Copyright (c) 2026 bhgv
 * EN: Strict cursor for the selected ANE descriptor XML subset. No VM objects,
 * entity expansion, DTD, external resources or general XML tree.
 * RU: Строгий курсор подмножества XML ANE. Нет объектов VM, подстановки
 * сущностей, DTD, внешних ресурсов или общего дерева XML.
 */
#ifndef FVM_ANE_XML_PRIVATE_H
#define FVM_ANE_XML_PRIVATE_H /* Private guard / Закрытая защита. */
#include "flashvm/ane.h"


/* EN: A cursor over validated UTF-8 input.
 * RU: Курсор над проверенным входом UTF-8. */
typedef struct ANE_XML
{
    const char *data; /* Borrowed bytes / Заимствованные байты. */
    size_t size;     /* Byte length / Длина. */
    size_t at;       /* Next byte / Следующий байт. */
} ANE_XML;


/* EN: Validate bytes and optional declaration; initialize cursor on success.
 * RU: Проверить байты и необязательную декларацию; задать курсор при успехе. */
int fvm_ane_xml_begin(ANE_XML *cursor, const char *data, size_t size);


/* EN: Skip XML spaces/comments. Return zero on malformed comment.
 * RU: Пропустить пробелы/комментарии. Ноль при повреждённом комментарии. */
int fvm_ane_xml_skip(ANE_XML *cursor);


/* EN: Inspect next literal string without advancing cursor.
 * RU: Проверить следующую строку без перемещения курсора. */
int fvm_ane_xml_starts(const ANE_XML *cursor, const char *text);


/* EN: Read one exact element start, with exactly the specified attribute
 * (or none if attribute is NULL); publish value and empty-tag flag.
 * RU: Прочитать точное начало элемента с ровно одним заданным атрибутом
 * (или без, если attribute NULL); записать значение и флаг пустого тега. */
int fvm_ane_xml_open(ANE_XML *cursor, const char *tag, const char *attribute,
    FVM_ANESpan *value, int *empty);


/* EN: Read the matching explicit closing tag.
 * RU: Прочитать соответствующий явный закрывающий тег. */
int fvm_ane_xml_close(ANE_XML *cursor, const char *tag);


/* EN: Borrow trimmed literal text up to the next markup; no entity expansion.
 * RU: Заимствовать обрезанный текст до следующей разметки; без сущностей. */
int fvm_ane_xml_text(ANE_XML *cursor, FVM_ANESpan *value);


/* EN: Compare a counted span to a literal.
 * RU: Сравнить срез с литералом. */
int fvm_ane_span_is(FVM_ANESpan span, const char *literal);


/* EN: Recognize version decimal components separated by single dots.
 * RU: Распознать десятичные компоненты версии, разделённые точками. */
int fvm_ane_version(FVM_ANESpan span);


/* EN: Recognize ASCII portable metadata tokens with dots, underscores and
 * hyphens; reject "." and "..".
 * RU: Распознать переносимые токены ASCII с точками, подчёркиванием и дефисами;
 * отвергнуть "." и "..". */
int fvm_ane_token(FVM_ANESpan span);
#endif
