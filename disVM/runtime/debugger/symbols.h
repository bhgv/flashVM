/* Copyright (c) 2026 bhgv
 * EN: Optional debugger symbol maps bound to a loaded module.
 * RU: Необязательные карты символов отладчика для загруженного модуля.
 */
#ifndef DVM_DEBUG_SYMBOLS_H
#define DVM_DEBUG_SYMBOLS_H
#include "script_symbols.h"

struct Module;
struct DVM_Namespace;


/* EN: Borrow immutable compiler or companion symbols for the life of module.
 * RU: Заимствовать неизменяемые символы компилятора или файла на время жизни модуля. */
const SblMap *dvm_debug_module_symbols(const struct Module *module);


/* [GC:] EN: Publish debugger metadata after loading a module, optionally using
 * the adjacent SBL from the selected namespace. Module and group are borrowed.
 * RU: Опубликовать метаданные отладчика, по возможности со смежным SBL
 * из выбранного пространства имён. Модуль и пространство заимствуются. */
void dvm_debug_module_file(struct Module *module, struct DVM_Namespace *group, const char *path);
#endif
