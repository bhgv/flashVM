/* Copyright (c) 2026 bhgv
 * EN: Owned compiler type metadata on a loaded Dis module.
 * RU: Метаданные типов компилятора у загруженного модуля Dis.
 */
#ifndef DVM_MODULE_SHAPES_H
#define DVM_MODULE_SHAPES_H

#include "../../native/terminal/load_profile.h"
#include "../../native/terminal/ref_names.h"
#include "../../../tools/limbo-bootstrap/host/dis_interface.h"

struct Module;
struct Import;
struct Modlink;


/* EN: Attach a checked table after sourcepath's legacy NUL, if present.
 * start/end are borrowed parse bounds. Refusal leaves module unchanged.
 * RU: Присоединить проверенную таблицу после NUL пути исходника, если она есть.
 * start/end задают заимствованные границы. При отказе модуль сохраняется. */
int dvm_module_read_shapes(struct Module *module, const unsigned char *start, const unsigned char *end);


/* EN: Copy one compiled schema by validated export ordinal, or return zero.
 * RU: Скопировать схему по проверенному порядковому номеру экспорта либо вернуть ноль. */
int dvm_module_export_shape(const struct Module *module, size_t index, StyxCallShape *shape);

/* EN: Copy one local compiled shape for the exact import group used by load.
 * RU: Скопировать локальную схему для точной группы импортов текущего load. */
int dvm_module_import_shape(const struct Module *module, const struct Import *imports, size_t index, StyxCallShape *shape);


/* EN: Borrow metadata owned by the held module, or return an empty view.
 * RU: Заимствовать метаданные удержанного модуля либо вернуть пустое представление. */
StyxRpcRefNames dvm_module_ref_names(const struct Module *module);

/* EN: Encode callable offers from a rooted anchor into bounded borrowed storage.
 * RU: Закодировать вызываемые предложения удержанного anchor в ограниченный буфер. */
size_t dvm_loaded_profile(struct Modlink *anchor, unsigned char *bytes, size_t capacity);


/* EN: On success return owned metadata for this anchor's callable exports.
 * Free out->bytes when done. If no fields are named, return an empty view.
 * RU: При успехе вернуть собственные метаданные вызываемых экспортов anchor.
 * После использования освободить out->bytes. При отсутствии имён выдать пустой вид. */
int dvm_loaded_ref_names(struct Modlink *anchor, StyxRpcRefNames *out);

/* EN: Borrow the public interface bytes for the lifetime of the loaded module.
 * RU: Заимствовать байты открытого интерфейса на время жизни модуля. */
StyxRpcDisBytes dvm_module_description(const struct Module *module);


/* EN: Borrow public interface bytes of the exact rooted original module.
 * RU: Заимствовать байты открытого интерфейса точного удержанного модуля. */
StyxRpcDisBytes dvm_loaded_description(struct Modlink *anchor);
#endif
