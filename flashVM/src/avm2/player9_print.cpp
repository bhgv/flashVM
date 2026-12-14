/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep PrintJob state and captured pages in owner-managed objects.
 * RU: Хранить состояние PrintJob и снимки страниц в управляемых объектах владельца.
 */
#include "player9_services.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/array_generic.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../core/numeric_constants.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const unsigned long SettingsSlot = LibraryFirst; /* Private immutable settings array. */
const unsigned long PagesSlot = LibrarySecond;   /* Private array of captured page values. */
const unsigned long RevisionSlot = LibraryThird; /* Host registration that supplied the settings. */
const long MaxPages = 4096;                       /* Bound the retained job size in pages. */
const int PrintPageError = 2057;                  /* Failed or inactive job during page capture. */
const int PrintSendError = 2058;                  /* Cannot submit the job's captured pages. */
const char *const PrintFields[] = {"paperHeight", "paperWidth", "pageHeight", "pageWidth", "orientation"};
const size_t Orientation = sizeof(PrintFields) / sizeof(*PrintFields) - 1; /* Last setting, a string. */


/* EN: Check that the selected job still belongs to the current native provider.
 * RU: Проверить принадлежность выбранного задания текущему нативному обработчику. */
bool current_job(FVM_Object &job)
{
    const FVM_Value revision = load_slot(&job, RevisionSlot);
    return revision.type == FVM_VALUE_NUMBER && revision.number == job.owner->player9_revision &&
        load_object(&job, PagesSlot);
}


/* [GC:] EN: Ask the host for settings and publish a fresh empty job after validating all fields.
 * RU: Запросить настройки хоста и сохранить новое пустое задание после проверки всех полей. */
FVM_Result start_job(FVM_Object &job, FVM_Value &out)
{
    FVM_Context *context = job.owner;
    fvm_value_boolean(&out, false);
    if (current_job(job))
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Result result = player9_host(context, FVM_PLAYER9_PRINT_START, 0, 0, values[0]);
    if (result == FVM_UNSUPPORTED || (result == FVM_OK &&
        (values[0].type == FVM_VALUE_NULL || values[0].type == FVM_VALUE_UNDEFINED ||
         (values[0].type == FVM_VALUE_BOOLEAN && !values[0].boolean))))
    {
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *chosen = values[0].type == FVM_VALUE_OBJECT ? values[0].object : 0;
    long length = 0;
    if (!chosen || chosen->resource_kind != FVM_RESOURCE_ARRAY ||
        fvm_array_legacy_length(context, chosen, &length) != FVM_OK || length != static_cast<long>(Orientation + 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *settings = 0;
    result = fvm_array_create_like(context, 0, Orientation + 1, &settings, true);
    if (result == FVM_OK)
    {
        values[1] = object(settings);
        for (size_t i = 0; i <= Orientation && result == FVM_OK; ++i)
        {
            FVM_Value value = load_slot(chosen, i);
            if (i == Orientation)
            {
                if (!core_name(value, "portrait") && !core_name(value, "landscape"))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            else if (value.type != FVM_VALUE_NUMBER || !(value.number > 0) ||
                     value.number > FVM_INT32_MAX_NUMBER || static_cast<int>(value.number) != value.number)
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = fvm_array_legacy_store_element(context, settings, i, value);
        }
    }
    if (result == FVM_OK)
    {
        FVM_Object *pages = 0;
        result = fvm_array_create_like(context, 0, 0, &pages, true);
        if (result == FVM_OK)
        {
            values[2] = object(pages);
            job.indexed[SettingsSlot] = values[1];
            job.indexed[PagesSlot] = values[2];
            job.indexed[RevisionSlot] = number(context->player9_revision);
            fvm_value_boolean(&out, true);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result read_print_job(FVM_Object &job, const FVM_Value &name, FVM_Value &out)
{
    for (size_t i = 0; i <= Orientation; ++i)
    {
        if (core_name(name, PrintFields[i]))
        {
            FVM_Object *settings = load_object(&job, SettingsSlot);
            if (settings)
            {
                out = load_slot(settings, i);
            }
            else
            {
                out = i == Orientation ? object(0) : number(0);
            }
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See player9_services.hpp. / См. player9_services.hpp. */
FVM_Result call_print_job(FVM_Object &job, const FVM_Value &name, size_t count,
                          const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = job.owner;
    if (core_name(name, "start"))
    {
        return start_job(job, out);
    }
    const bool page = core_name(name, "addPage");
    if (!current_job(job))
    {
        return raise_error(context, NativeError, "PrintJob has no active job", page ? PrintPageError : PrintSendError);
    }
    fvm_detail::vector<FVM_Value> values(count + 2);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Object *pages = load_object(&job, PagesSlot);
    values[0] = load_slot(&job, SettingsSlot);
    long length = 0;
    FVM_Result result = fvm_array_legacy_length(context, pages, &length);
    if (result != FVM_OK)
    {
        return result;
    }
    if (page)
    {
        if (length >= MaxPages)
        {
            return raise_error(context, NativeError, "PrintJob page limit reached", PrintPageError);
        }
        for (size_t i = 0; i < count; ++i)
        {
            values[i + 1] = args[i];
        }
        result = player9_host(context, FVM_PLAYER9_PRINT_PAGE, count + 1, values.begin(), values.back());
        if (result == FVM_OK)
        {
            result = fvm_array_legacy_store_element(context, pages, length, values.back());
        }
    }
    else
    {
        values[1] = object(pages);
        FVM_Value ignored;
        result = player9_host(context, FVM_PLAYER9_PRINT_SEND, values.size(), values.begin(), ignored);
        if (result == FVM_OK)
        {
            fvm_value_undefined(&job.indexed[PagesSlot]);
        }
    }
    return result == FVM_UNSUPPORTED ?
        raise_error(context, NativeError, "PrintJob host could not process the job", page ? PrintPageError : PrintSendError) : result;
}
}
