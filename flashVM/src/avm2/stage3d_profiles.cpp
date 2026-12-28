/* Copyright (c) 2026 bhgv
 * EN: Versioned Stage3D profile constants and bounds of constrained presentation.
 * RU: Константы профилей Stage3D по версиям и границы ограниченного вывода.
 */
#include "stage3d_private.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "../standard/stage_avm1.hpp"

namespace fvm_avm2
{


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_profile(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (!caller_api_at_least(context, FVM_AVM2_API_FP11_4))
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "BASELINE"))
    {
        return fvm_value_string(&out, "baseline");
    }
    if (core_name(name, "BASELINE_CONSTRAINED"))
    {
        return fvm_value_string(&out, "baselineConstrained");
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
bool stage3d_fits(FVM_Object &plane, double x, double y, unsigned int width, unsigned int height)
{
    const double stage_width = fvm_stage_logical_extent(plane.owner, true);
    const double stage_height = fvm_stage_logical_extent(plane.owner, false);
    /* EN: Ordered comparisons also reject NaN; never cast coordinates.
     * RU: Упорядоченные сравнения отвергают NaN; не приводить координаты. */
    return x >= 0 && y >= 0 && x + width <= stage_width && y + height <= stage_height;
}
}
