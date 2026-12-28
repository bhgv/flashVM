/* Copyright (c) 2026 bhgv
 * [GC:] EN: Store and enforce the Player 9 per-movie cross-script grants.
 * RU: Хранить и проверять разрешения Player 9 на доступ к отдельным фильмам.
 */
#include "movie_security.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "loader_source.hpp"
#include "loader_state.hpp"

#define FVM_AVM2_DOMAIN_GRANT_LIMIT 1024U /* Maximum distinct host entries for either grant list. */

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char SecureGrants[] = "__avm2_movie_secure_grants"; /* Remote grants without https downgrade. */
const char InsecureGrants[] = "__avm2_movie_insecure_grants"; /* Remote grants including https downgrade. */
const char ExactSettings[] = "__avm2_movie_exact_settings";  /* Explicit Boolean, absent means true. */
const char SettingsLocked[] = "__avm2_movie_settings_used"; /* Remote settings have selected a scope. */


/* EN: Resolve an exact hostname or documented URL argument without resolving DNS.
 * RU: Получить точное имя хоста или URL из аргумента, обходясь без разрешения DNS. */
fvm_detail::string grant_name(const FVM_Value &value)
{
    const size_t size = fvm_string_size(value);
    if (value.type != FVM_VALUE_STRING || !size || std::memchr(value.string, 0, size))
    {
        return fvm_detail::string();
    }
    if (size == 1 && *value.string == '*')
    {
        return fvm_detail::string("*");
    }
    const fvm_connections::Origin origin = fvm_connections::origin(value, 0);
    return origin.remote ? origin.domain : fvm_connections::hostname(value.string, size);
}


/* EN: Match an explicit hostname or a wildcard on the owning movie's private table.
 * RU: Найти разрешённое точное имя хоста или звёздочку в таблице фильма. */
bool accepts(FVM_Object *movie, const char *table, const fvm_detail::string &domain)
{
    FVM_Object *grants = 0;
    return movie && private_object(movie, table, grants) == FVM_OK &&
        (grants->properties.find(domain) != grants->properties.end() ||
         grants->properties.find("*") != grants->properties.end());
}
}


/* [GC:] EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
MovieSecurityScope::MovieSecurityScope(FVM_Context &owner, FVM_Object *domain)
    : owner_(owner), previous_(owner.avm2_calling_movie), root_(&owner, domain)
{
    owner_.avm2_calling_movie = domain;
}


/* [GC:] EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
MovieSecurityScope::~MovieSecurityScope()
{
    owner_.avm2_calling_movie = previous_;
}


/* EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
FVM_Object *display_security_movie(FVM_Object *clip)
{
    FVM_Object *data = 0;
    return clip && state(clip, data) == FVM_OK ? fvm_avm2_timeline_domain(data) : 0;
}


/* EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
bool movie_allows_script(FVM_Object *target, const fvm_connections::Origin &from,
                         const fvm_connections::Origin &to)
{
    return fvm_connections::same_origin(from, to) ||
        (from.remote && to.remote && (accepts(target, InsecureGrants, from.domain) ||
            ((!to.secure || from.secure) && accepts(target, SecureGrants, from.domain))));
}


/* [GC:] EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
FVM_Result query_display_script(FVM_Context *context, FVM_Object *clip, bool &allowed)
{
    FVM_Object *caller = context->avm2_calling_movie;
    FVM_Object *target = display_security_movie(clip);
    if (!caller || !target || caller == target)
    {
        allowed = true;
        return FVM_OK;
    }
    FVM_Value from, to;
    const FVM_Result source = read_load_origin(caller, from);
    const FVM_Result destination = read_load_origin(target, to);
    if (source == FVM_NOT_FOUND || destination == FVM_NOT_FOUND)
    {
        allowed = true;
        return FVM_OK; /* Headless ABC plans may have no associated SWF source. */
    }
    if (source != FVM_OK || destination != FVM_OK)
    {
        return source == FVM_OK ? destination : source;
    }
    allowed = movie_allows_script(target, fvm_connections::origin(from, 0), fvm_connections::origin(to, 0));
    return FVM_OK;
}


/* [GC:] EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
FVM_Result check_display_script(FVM_Context *context, FVM_Object *clip, unsigned int error_id)
{
    bool allowed = false;
    const FVM_Result result = query_display_script(context, clip, allowed);
    return result != FVM_OK || allowed ? result :
        raise_error(context, NativeSecurityError, "Display object is in another movie sandbox", error_id);
}


/* EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
bool exact_movie_settings(FVM_Context *context)
{
    FVM_Value mode;
    return !context->avm2_calling_movie || field(context->avm2_calling_movie, ExactSettings, mode) != FVM_OK ||
        mode.type != FVM_VALUE_BOOLEAN || mode.boolean;
}


/* [GC:] EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
FVM_Result set_exact_movie_settings(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *movie = context->avm2_calling_movie;
    if (!movie)
    {
        return FVM_NOT_FOUND;
    }
    if (movie->properties.find(SettingsLocked) != movie->properties.end())
    {
        return raise_error(context, NativeSecurityError, "Player settings have already selected a domain", 0);
    }
    FVM_Value mode = value;
    const FVM_Result result = coerce(context, mode, BooleanType);
    if (result == FVM_OK)
    {
        movie->properties[ExactSettings] = mode;
    }
    return result;
}


/* EN/RU: See movie_security.hpp. / См. movie_security.hpp. */
void lock_movie_settings(FVM_Context *context)
{
    if (context->avm2_calling_movie)
    {
        fvm_value_boolean(&context->avm2_calling_movie->properties[SettingsLocked], true);
    }
}


/* [GC:] EN: Commit all validated remote grants on this movie in a single publication.
 * RU: Опубликовать все проверенные разрешения вызывающего фильма за одну операцию. */
FVM_Result ServiceOperation::security_domains(bool insecure, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Object *movie = frame_.script_.movie.resource;
    FVM_Context *context = frame_.script_.context;
    fvm_value_undefined(&out);
    if (!movie || !count)
    {
        return FVM_OK;
    }
    const char *table = insecure ? InsecureGrants : SecureGrants;
    FVM_Object *original = 0, *updated = 0;
    FVM_Result result = fvm_object_create(context, &updated);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, updated);
    /* Each coercion can run script and extend the same grant list. Keep the
     * newly requested names separately until all coercions have finished.
     * Приведение может исполнить сценарий и расширить список. Сохраняем
     * новые имена отдельно до завершения всех приведений. */
    for (size_t i = 0; i < count; ++i)
    {
        result = frame_.script_.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value value = args[i];
        result = frame_.coerce_operand(value, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
        const fvm_detail::string domain = grant_name(value);
        if (!domain.empty())
        {
            fvm_value_boolean(&updated->properties[domain], true);
        }
    }
    if (private_object(movie, table, original) == FVM_OK)
    {
        for (Properties::const_iterator name = original->properties.begin(); name != original->properties.end(); ++name)
        {
            updated->properties[name->first] = name->second;
        }
    }
    if (updated->properties.size() > FVM_AVM2_DOMAIN_GRANT_LIMIT)
    {
        return FVM_OUT_OF_MEMORY;
    }
    movie->properties[table] = object(updated);
    return FVM_OK;
}
}
