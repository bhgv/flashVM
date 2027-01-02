/* Copyright (c) 2027 bhgv
 * EN: Assemble native MovieClip operations in dependency order.
 * RU: Собрать нативные операции MovieClip в порядке зависимостей.
 */
/* FlashVM: Built-in ActionScript objects: movieclip.
 * File: src/standard/movieclip.cpp.
 */
#include "../gc/common/bulk_property_loss.hpp"
#include "movieclip_pointer_dirty.hpp"
#include "movieclip_numeric.hpp"
#include "authored_text.hpp"
#include "movieclip_quality.hpp"
#include "movieclip_pen.hpp"
#include "movieclip_call_frame_selector.hpp"
#include "movieclip_legacy_options.hpp"
#include "movieclip_dimensions.hpp"
#include "movieclip_location.hpp"
#include "movieclip_content.hpp"
#include "movieclip_content_methods.hpp"
#include "../swf/clip_action_policy.hpp"
#include "flashvm/clip_actions.h"
#include "stage_update.hpp"
#include "../avm2/stage.hpp"
#include "../render/quality_internal.hpp"
#include "../capi/path_geometry_constants.h"
#include "../capi/path_internal.hpp"
#include "../render/movie_raster.hpp"
#include "../render/movie_raster_cache.hpp"
#include "../render/movie_raster_debug.hpp"
#include "../core/movie_debug/debug_clip_tree.hpp"
#include "../render/movie_layer_capture.hpp"
#include "../render/movie_preview_layers.hpp"
#include "../core/debug_snapshot.h"


#include "../core/string_internal.hpp"
#include "movieclip_state.hpp"
#include "movieclip_viewport.hpp"
#include "movieclip_construction.hpp"
#include "constructor_identity.hpp"
#include "movieclip_lockroot.hpp"
#include "movieclip_pointer.hpp"
#include "movieclip_point.hpp"
#include "movieclip_drag.hpp"
#include "movieclip_constants.h"
#include "line_style_constants.h"
#include "line_style_state.hpp"
#include "clip_filters.hpp"
#include "movieclip_effects.hpp"
#include "movie_loader.hpp"
#include "movieclip_video.hpp"
#include "../render/redraw_outline.hpp"
#include "../swf/video.hpp"
#include "video_class.hpp"
#include "movieclip_morph.hpp"
#include "movieclip_storage.hpp"
#include "movieclip_path_hull.hpp"
#include "movieclip_levels.hpp"
#include "movieclip_path_constants.h"
#include "../avm1/display_property_ids.h"
#include "../avm1/block.hpp"
#include "../core/source_origin.hpp"
#include "../swf/retained_bytes.hpp"
#include "movieclip_button.hpp"
#include "movieclip_scale_grid.hpp"
#include "text_edit.hpp"
#include "text_binding.hpp"
#include "text_html.hpp"
#include "movieclip_scene.hpp"
#include "movieclip_mask.hpp"
#include "movieclip_control_input.hpp"
#include "../swf/import_assets.hpp"
#include "movieclip_tab_focus.hpp"
#include "movieclip_sound.hpp"
#include "transform_scene.hpp"
#include "gradient.hpp"
#include "gradient_constants.h"
#include "bitmap_fill.hpp"
#include "bitmap_draw.hpp"
#include "connection/net_video_access.hpp"
#include "bitmap_state.hpp"
#include "function_state.hpp"
#include "base_state.hpp"
#include "../core/call_scope.hpp"
#include "../core/optional_method.hpp"
#include "../core/depth_order.hpp"
#include "movieclip_order.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
#include "../avm2/domain_resource.hpp"
#include "../avm2/events.hpp"
#include "../avm2/frame_phases.hpp"
#include "../avm2/game_input_events.hpp"
#include "../avm2/loader.hpp"
#include "../avm2/scene.hpp"
#include "../avm2/text_snapshot_metrics.hpp"
#include "../avm2/timeline.hpp"
#include "../avm2/timeline_events.hpp"
#include "../avm2/timeline_fields.hpp"
#include "flashvm/property.h"
#include "flashvm/serialization.h"
#include "flashvm/movieclip.h"
#include "flashvm/scene3d.h"
#include "flashvm/function.h"
#include "flashvm/standard.h"
#include "flashvm/standard_text.h"
#include "text_display.hpp"
#include "text_embedded_font.hpp"
#include "flashvm/avm1.h"
#include "flashvm/path.h"
#include "flashvm/stroke_outline.h"
#include "flashvm/gc.h"
#include "../core/native_call_guard.hpp"
#include <cmath>
#include <cfloat>
#include <climits>
#include <cstring>
#include <cstdio>
#include <new>
#include <limits>
#include "string_order.hpp"
#include "async_tasks.hpp"

namespace
{ /* Define anonymous enum and its representation. */


enum
{
    CLIP = FVM_RESOURCE_MOVIECLIP,
    CLIP_CLASS = FVM_RESOURCE_MOVIECLIP_CLASS
};

using fvm_movieclip_storage::Slots;
using fvm_movieclip_storage::Properties;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;
using fvm_movieclip_storage::state;
using fvm_movieclip_storage::field;
using fvm_movieclip_storage::private_object;
using fvm_movieclip_storage::parent;
using fvm_movieclip_storage::integer_field;
using fvm_movieclip_storage::depth_field;
using fvm_movieclip_storage::slot_bias;
using fvm_movieclip_storage::slot_key;


#include "movieclip_factory.inc"
#include "movieclip_display_names.inc"
#include "movieclip_attachment.inc"
#include "movieclip_sibling_depth.inc"
#include "movieclip_local_transform.inc"
#include "movieclip_playhead.inc"
#include "movieclip_pen_styles.inc"
#include "movieclip_pen_commands.inc"
#include "movieclip_paint_envelope.inc"
#include "movieclip_sizing.inc"
#include "movieclip_shape_query.inc"
#include "movieclip_inherited_paint.inc"
#include "movieclip_clip_renderer.inc"
#include "movieclip_frame_dispatch.inc"
#include "movieclip_advance_tree.inc"
#include "movieclip_method_bindings.inc"
} // namespace

#include "movieclip_pen_entry.inc"
#include "movieclip_scene_queries.inc"
#include "movieclip_scene_edits.inc"
#include "movieclip_intrinsics.inc"
#include "movieclip_frame_entry.inc"
#include "movieclip_transform_entry.inc"
#include "movieclip_playback_entry.inc"
#include "movieclip_render_entry.inc"
#include "movieclip_prototype_entry.inc"
