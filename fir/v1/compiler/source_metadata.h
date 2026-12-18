/* Copyright (c) 2026 bhgv
 * EN: Record source metadata during the native project parse.
 * RU: Записывать метаданные при штатном разборе проекта AS3.
 */
#ifndef FIR_SOURCE_METADATA_H
#define FIR_SOURCE_METADATA_H
#include "source_project.h"


/* EN: Return the current annotation table size as the start of a new range.
 * RU: Вернуть длину таблицы аннотаций как начало нового диапазона. */
unsigned source_metadata_mark(void);


/* EN: Add a copied annotation name to the current source unit.
 * RU: Добавить копию имени аннотации в текущую единицу исходника. */
void source_metadata_open(const char *name, SourceMark at);


/* EN: Append a copied key and counted value to the latest annotation.
 * RU: Добавить копию ключа и строки заданной длины в последнюю аннотацию. */
void source_metadata_value(const char *key, const char *value, size_t size, SourceMark at);


/* EN: Decode the latest captured token into value with room for FIR_TEXT bytes.
 * RU: Декодировать последний токен в value размером не менее FIR_TEXT байтов. */
size_t source_metadata_token(int quoted, char *value);


/* EN: Return the annotations which followed the given mark.
 * RU: Вернуть аннотации, прочитанные после позиции mark. */
FirAbcMetadataRange source_metadata_since(unsigned mark);


/* EN: Attach the range following mark to the exported declaration.
 * RU: Связать диапазон после mark с экспортируемой декларацией. */
void source_metadata_export(unsigned mark);


/* EN: Drop an unused suffix of annotations before continuing with later declarations.
 * RU: Удалить неиспользованный хвост аннотаций до чтения следующих деклараций. */
void source_metadata_discard(FirAbcMetadataRange range);


/* EN: Attach the range following mark to the next class member.
 * RU: Связать диапазон после mark со следующим членом класса. */
void source_class_metadata(unsigned mark);


/* EN: End the current member annotation range and discard annotations without a trait.
 * RU: Завершить диапазон аннотаций члена и удалить аннотации без члена ABC. */
void source_class_metadata_finish(void);
#endif
