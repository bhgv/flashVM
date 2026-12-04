/* Copyright (c) 2026 bhgv
 * EN: Stage optional Flash Player 8 container APIs on the flash namespace.
 * RU: Подготовить интерфейсы контейнера Flash Player 8 в пространстве flash.
 */
#ifndef FVM_HOST_SERVICES_HPP
#define FVM_HOST_SERVICES_HPP /* Private standard installation boundary. */
#include "connection/connections.hpp"
#include "movieclip_storage.hpp"

#define FVM_HOST_SERVICES_VERSION 0x1000U /* Hide SWF8 host API members from earlier profiles. */


/* [GC:] EN: Add flash.external to flash before publishing the standard globals.
 * object_proto is the standard Object prototype borrowed from the same context.
 * RU: Добавить flash.external в flash до публикации глобалов. object_proto —
 * заимствованный стандартный прототип Object в том же контексте. */
FVM_Result fvm_external_stage(FVM_Context *, FVM_Object *flash, FVM_Object *object_proto);


/* [GC:] EN: Stage FileReference in flash.net using the standard prototypes in globals.
 * RU: Подготовить FileReference в flash.net со стандартными прототипами из globals. */
FVM_Result fvm_file_reference_stage(FVM_Context *, FVM_Object *flash, fvm_movieclip_storage::Properties &globals);

/* [GC:] EN: Stage FileReferenceList beside file_class in the existing flash.net namespace.
 * RU: Подготовить FileReferenceList рядом с file_class в существующем flash.net. */
FVM_Result fvm_file_reference_list_stage(FVM_Context *, FVM_Object *space, FVM_Object *file_class,
    fvm_movieclip_storage::Properties &globals);

extern const fvm_connections::Binding fvm_external_bindings[]; /* Serialization IDs for ExternalInterface. */
extern const fvm_connections::Binding fvm_file_bindings[];     /* Serialization IDs for FileReference. */
extern const fvm_connections::Binding fvm_file_list_bindings[]; /* Serialization IDs for FileReferenceList. */

#endif
