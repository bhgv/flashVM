/* Copyright (c) 2026 bhgv
 * [GC:] EN: Track the calling movie and its explicit script-access grants.
 * RU: Учитывать вызывающий фильм и явные разрешения доступа к его сценарию.
 */
#ifndef FVM_AVM2_MOVIE_SECURITY_HPP
#define FVM_AVM2_MOVIE_SECURITY_HPP
#include "../core/object_root_scope.hpp"
#include "../standard/connection/connections.hpp"

#define FVM_AVM2_CROSS_DISPLAY_ERROR 2121U /* Cross-sandbox display object access. */
#define FVM_AVM2_CROSS_APPLICATION_DOMAIN_ERROR 2119U /* Cross-sandbox application domain access. */

namespace fvm_avm2
{


/* EN: Classify the caller and its root conservatively. AUTO denotes legacy
 * routing. A remote source cannot inherit a local trusted grant.
 * RU: Определить режим вызывающего и корня. AUTO означает прежние правила.
 * Удалённый источник не наследует локальное доверие. */
enum MovieSandbox
{
    LegacyLocal,    /* Historical local access / Прежний локальный режим. */
    LegacyRemote,   /* Historical remote access / Прежний удалённый режим. */
    LocalFile,      /* VFS / Файлы. */
    LocalNetwork,   /* Network / Сеть. */
    LocalTrusted,   /* Explicit local host trust / Доверие хоста. */
    RemoteMovie     /* Remote, no local file grant / Удалённый без доступа к VFS. */
};


/* [GC:] EN: Resolve the active owner's sandbox from native source metadata.
 * RU: Получить режим активного владельца по нативным метаданным источника. */
MovieSandbox movie_sandbox(FVM_Context *context);


/* [GC:] EN: Reject a mounted file read or a network bridge before dispatch.
 * RU: Проверить чтение VFS или сетевой мост до передачи запроса. */
FVM_Result check_movie_access(FVM_Context *context, bool file);


/* [GC:] EN: Classify a borrowed URL before dispatch to a data provider.
 * RU: Определить тип заимствованного URL перед запросом к провайдеру. */
FVM_Result check_movie_url(FVM_Context *context, const FVM_Value &url);


/* [GC:] EN: Hold the domain during an interpreted or native ABC activation.
 * RU: Удерживать домен при исполнении ABC интерпретатором или нативным кодом. */
class MovieSecurityScope
{
    FVM_Context &owner_;       /* Context on the executing thread. */
    FVM_Object *previous_;     /* Domain of the enclosing activation, if any. */
    FVM_ObjectRootScope root_; /* Domain borrowed by context while this scope is live. */

  public:

    /* [GC:] EN: Publish domain as the caller until this activation returns.
     * RU: Опубликовать domain как вызывающий фильм до окончания активации. */
    MovieSecurityScope(FVM_Context &owner, FVM_Object *domain);

    /* EN: Restore the enclosing activation. / RU: Восстановить внешнюю активацию. */
    ~MovieSecurityScope();
};


/* EN: Read the AVM2 domain of a display object, when it has native SWF provenance.
 * RU: Получить домен AVM2 объекта сцены, если у него есть нативное происхождение SWF. */
FVM_Object *display_security_movie(FVM_Object *clip);


/* EN: Test whether target grants script access to a caller from the stated origin.
 * Grants apply to the defining movie even when loaders share an ApplicationDomain.
 * RU: Проверить допуск вызывающего указанного происхождения к сценарию target.
 * Разрешения принадлежат фильму, даже если загрузчики разделяют ApplicationDomain. */
bool movie_allows_script(FVM_Object *target, const fvm_connections::Origin &from,
                         const fvm_connections::Origin &to);


/* [GC:] EN: Inspect script access to clip without creating a guest exception;
 * write allowed on success, propagate origin lookup failures unchanged.
 * RU: Проверить доступ к clip без исключения гостя; записать allowed при
 * успехе, иначе вернуть ошибку определения происхождения. */
FVM_Result query_display_script(FVM_Context *context, FVM_Object *clip, bool &allowed);


/* [GC:] EN: Guard a display edge obtained by the currently executing SWF.
 * RU: Проверить доступ к ссылке на объект сцены из исполняемого SWF. */
FVM_Result check_display_script(FVM_Context *context, FVM_Object *clip,
                               unsigned int error_id = FVM_AVM2_CROSS_DISPLAY_ERROR);


/* EN: Read the current movie's settings mode or report the exact-domain default.
 * RU: Прочитать режим данного фильма либо вернуть точный домен по умолчанию. */
bool exact_movie_settings(FVM_Context *context);


/* [GC:] EN: Set the mode before this movie's first effective remote settings decision.
 * RU: Задать режим до первого фактического выбора сетевых настроек фильма. */
FVM_Result set_exact_movie_settings(FVM_Context *context, const FVM_Value &value);


/* EN: Freeze the mode once a concrete remote settings scope is used.
 * RU: Зафиксировать режим после выбора конкретной области сетевых настроек. */
void lock_movie_settings(FVM_Context *context);
}
#endif
