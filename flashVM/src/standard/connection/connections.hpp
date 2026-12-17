/* Copyright (c) 2026 bhgv
 * EN: Shared class staging, source origin and owner-side connection lifecycle.
 * RU: Общая подготовка классов, происхождение SWF и жизненный цикл соединений.
 */
#ifndef FVM_AVM1_CONNECTIONS_HPP
#define FVM_AVM1_CONNECTIONS_HPP /* Private connection contracts. */
#include "../../core/runtime.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/gc.h"
#include "flashvm/property.h"

#define FVM_XML_SOCKET_CLASS_VERSION 0x0008U /* Ignore the XMLSocket global before SWF5. */
#define FVM_LOCAL_CONNECTION_CLASS_VERSION 0x0080U /* Ignore LocalConnection before SWF6. */
#define FVM_SYSTEM_NAMESPACE_VERSION 0x0080U /* Ignore the System global before SWF6. */

namespace fvm_connections
{
typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties; /* Staged managed properties. */


/* EN: Built-in connection callback and its stable graph serialization binding.
 * RU: Нативный обработчик соединения и его привязка для передачи графа. */
struct Binding
{
    unsigned long id;            /* Stable native callback number. */
    const char *name;            /* Name of method, or null for constructor. */
    FVM_NativeFunction callback; /* Callback for the owner thread. */
};


/* EN: Source of the current ActionScript execution, copied from native clip metadata.
 * RU: Источник текущего ActionScript, скопированный из нативных данных клипа. */
struct Origin
{
    fvm_detail::string source; /* Full clip source when supplied by the host. */
    fvm_detail::string domain; /* Canonical hostname, or localhost for a local origin. */
    unsigned int version;      /* Source SWF version, or the modern AVM1 profile for a host call. */
    bool remote;               /* Origin is an HTTP(S) URL with a valid hostname. */
    bool secure;               /* Origin uses HTTPS. */
};


/* [GC:] EN: Copy the origin of a rooted clip, or the active movie when clip is null.
 * RU: Скопировать происхождение удерживаемого клипа либо активного фильма при clip=null. */
Origin origin(FVM_Context *context, FVM_Object *clip = 0);


/* EN: Classify a counted native source URL without reading mutable script properties.
 * RU: Классифицировать нативный URL с длиной без чтения изменяемых свойств сценария. */
Origin origin(const FVM_Value &source, unsigned int version);


/* EN: Compare the effective domain and its transport sandbox.
 * RU: Сравнить домен и его транспортную песочницу. */
bool same_origin(const Origin &first, const Origin &second);


/* EN: Parse a counted hostname or IPv6 literal; return its canonical ASCII text or empty.
 * RU: Разобрать имя или IPv6-адрес заданной длины; вернуть каноническое имя или пустую строку. */
fvm_detail::string hostname(const char *, size_t);


/* [GC:] EN: Stage a class and its prototype, optionally rooting the class in its methods.
 * RU: Подготовить класс и прототип, при необходимости удерживая класс в его методах. */
FVM_Result stage(FVM_Context *, Properties &, const char *, const Binding *, size_t, bool, FVM_Object **);


/* [GC:] EN: Construct an instance from the class rooted in userdata. With reuse_super_receiver,
 * return the existing receiver of a loaded AS2 super constructor call in out, preserving its
 * prototype. The class callback must initialize that receiver and handle repeated calls safely.
 * RU: Создать экземпляр удерживаемого класса из userdata. При reuse_super_receiver записать
 * в out существующий объект вызова конструктора super в загруженном AS2, сохранив прототип.
 * Обработчик класса инициализирует этот объект и безопасно обрабатывает повторные вызовы. */
FVM_Result construct(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *,
    bool reuse_super_receiver = false);


/* [GC:] EN: Publish native XMLSocket and LocalConnection classes as one installation stage.
 * RU: Подготовить XMLSocket и LocalConnection на одном этапе установки. */
FVM_Result stage_xml_socket(FVM_Context *, Properties &);
FVM_Result stage_local_connection(FVM_Context *, Properties &);

/* [GC:] EN: Stage the System.security namespace and its policy registration method.
 * RU: Подготовить пространство System.security и метод регистрации политики. */
FVM_Result stage_socket_security(FVM_Context *, Properties &);


/* [GC:] EN: Poll ready events of one service and set pending for later owner turns.
 * RU: Опросить готовые события службы и выставить pending для последующих проходов владельца. */
FVM_Result poll_xml_socket(FVM_Context *, int &pending);
FVM_Result poll_local_connection(FVM_Context *, int &pending);


/* [GC:] EN: Quiesce native connections before destroying the owning context.
 * RU: Остановить нативные соединения перед удалением контекста-владельца. */
void close_xml_sockets(FVM_Context *);
void close_local_connections(FVM_Context *);

extern const Binding xml_socket_bindings[];   /* Terminated XMLSocket callback table. */
extern const Binding local_connection_bindings[]; /* Terminated LocalConnection callback table. */
extern const Binding socket_security_bindings[]; /* Terminated System.security callback table. */
}


/* EN: Map built-in connection callbacks to or from their portable ID; return zero if unknown.
 * RU: Найти переносимый ID обработчика соединения или обработчик по ID; ноль при отсутствии. */
unsigned long fvm_connection_callback_id(FVM_NativeFunction);
FVM_NativeFunction fvm_connection_callback_from_id(unsigned long);
#endif
