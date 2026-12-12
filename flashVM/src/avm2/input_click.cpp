/* Copyright (c) 2026 bhgv
 * EN: Match consecutive complete pointer clicks on the same live target.
 * RU: Сопоставлять последовательные полные щелчки по одной действующей цели.
 */
#include "input_target.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const fvm_detail::string LastClick("avm2_last_click"); /* Managed target of the previous release. */
const fvm_detail::string ClickTime("avm2_click_time"); /* Native timestamp of that release. */
const double PairIntervalMs = 500.0;                  /* Default input window in monotonic milliseconds. */
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
LoaderEvent next_pointer_click(FVM_Object &stage, FVM_Object &target, double now)
{
    FVM_Object *previous = 0;
    FVM_Value time;
    const bool paired = now >= 0 && private_object(&stage, LastClick.c_str(), previous) == FVM_OK &&
        previous == &target && field(&stage, ClickTime.c_str(), time) == FVM_OK && now >= time.number &&
        now - time.number <= PairIntervalMs;
    if (paired || now < 0)
    {
        stage.properties.erase(LastClick);
    }
    else
    {
        stage.properties[ClickTime] = number(now);
        stage.properties[LastClick] = object(&target);
    }
    return paired && double_click_enabled(target) ? MouseDoubleClick : MouseClick;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
void discard_pointer_click(FVM_Object &stage, bool detached_only)
{
    FVM_Object *target = 0;
    if (!detached_only || (private_object(&stage, LastClick.c_str(), target) == FVM_OK &&
                          target != &stage && !attached_to_stage(target)))
    {
        stage.properties.erase(LastClick);
    }
}
}
