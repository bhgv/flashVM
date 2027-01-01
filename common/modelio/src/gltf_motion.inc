/* Copyright (c) 2027 bhgv
 * EN: Checked animation sampling with the same BIN and palette rules as skins.
 * RU: Движение с теми же проверками BIN и палитры, что и у скелетных сеток.
 */
#include "modelio/gltf_motion.h"


/* EN/RU: Contract/Договор — gltf_motion.h. */
void modelio_gltf_motion_free(modelio_gltf_motion *motion)
{
    if (motion) {
        free(motion->poses);
        free(motion);
    }
}


/* EN: Read seconds from clock into motion or compare with the first track.
 * Require an identical sequence, even if stored in a different accessor.
 * RU: Записать время clock в motion или сравнить с первой дорожкой.
 * Нужна одинаковая последовательность даже в разных аксессорах. */
static modelio_glb_status motion_times(const cgltf_data *doc, const unsigned char *bin,
    const cgltf_accessor *clock, modelio_gltf_motion *motion, int first)
{
    GltfSpan times;
    size_t i;
    modelio_glb_status status;
    if (clock->component_type != cgltf_component_type_r_32f || clock->type != cgltf_type_scalar ||
        clock->count != motion->key_count || !clock->has_min || !clock->has_max) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    status = span(doc, bin, clock, sizeof(float), sizeof(float), 0, &times);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    for (i = 0; i < times.count; ++i) {
        float t;
        if (!read_floats(times.bytes+i*times.stride, &t, 1) ||
            t < 0 || (i && t <= motion->seconds[i-1])) {
            return MODELIO_GLB_MALFORMED;
        }
        if (!first && t != motion->seconds[i]) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        motion->seconds[i] = t;
    }
    if (clock->min[0] != motion->seconds[0] || clock->max[0] != motion->seconds[times.count-1]) {
        return MODELIO_GLB_MALFORMED;
    }
    return MODELIO_GLB_OK;
}


/* EN: Apply a translation or unit quaternion column from channel. Record
 * written paths per joint in mask to reject duplicates before publication.
 * RU: Применить смещения или единичные кватернионы channel. В mask отметить
 * уже заданные свойства каждого сустава и исключить повторы до выдачи. */
static modelio_glb_status motion_track(const cgltf_data *doc, const unsigned char *bin,
    const cgltf_animation_channel *channel, unsigned char *mask, modelio_gltf_motion *motion, int first)
{
    const cgltf_animation_sampler *sampler = channel->sampler;
    const cgltf_accessor *output;
    const int rotation = channel->target_path == cgltf_animation_path_type_rotation;
    const unsigned char flag = rotation ? 2 : 1;
    const size_t lanes = rotation ? 4 : 3;
    size_t joint, i;
    modelio_glb_status status;
    GltfSpan samples;
    if (!sampler || !sampler->input || !sampler->output || !channel->target_node) {
        return MODELIO_GLB_MALFORMED;
    }
    if ((!rotation && channel->target_path != cgltf_animation_path_type_translation) ||
        sampler->interpolation != cgltf_interpolation_type_linear) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    for (joint = 0; joint < motion->joint_count; ++joint) {
        if (doc->skins->joints[joint] == channel->target_node) {
            break;
        }
    }
    if (joint == motion->joint_count) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    if (mask[joint] & flag) {
        return MODELIO_GLB_MALFORMED;
    }
    mask[joint] |= flag;
    status = motion_times(doc, bin, sampler->input, motion, first);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    output = sampler->output;
    if (output->type != (rotation ? cgltf_type_vec4 : cgltf_type_vec3) ||
        output->component_type != cgltf_component_type_r_32f || output->count != motion->key_count) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    status = span(doc, bin, output, lanes*sizeof(float), sizeof(float), 0, &samples);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    for (i = 0; i < samples.count; ++i) {
        modelio_gltf_pose *pose = motion->poses + i*motion->joint_count + joint;
        float *dst = rotation ? pose->rotation : pose->translation;
        if (!read_floats(samples.bytes+i*samples.stride, dst, lanes)) {
            return MODELIO_GLB_MALFORMED;
        }
        if (rotation) {
            double norm = 0;
            size_t k;
            for (k = 0; k < lanes; ++k) {
                norm += (double)dst[k]*dst[k];
            }
            if (!(fabs(norm-1) <= MODELIO_SKIN_EPSILON)) {
                return MODELIO_GLB_MALFORMED;
            }
        }
    }
    return MODELIO_GLB_OK;
}


/* EN: Start from local bind transforms, then overlay the selected animation.
 * Reserve every owned byte from remaining before allocating the first row.
 * RU: Наложить выбранное движение на локальную исходную позу. Проверить
 * весь размер результата по remaining до первого выделения. */
static modelio_glb_status motion_build(const cgltf_data *doc, const unsigned char *bin,
    size_t size, size_t index, size_t remaining, modelio_gltf_motion **out)
{
    const cgltf_animation *clip;
    modelio_gltf_motion *motion;
    size_t keys, count, i;
    unsigned char mask[MODELIO_SKIN_JOINTS] = {0};
    modelio_glb_status status = modelio_gltf_check_bin(doc, bin, size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (index >= doc->animations_count) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = skin_roots(doc);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    clip = doc->animations + index;
    if (!clip->channels_count || !clip->channels[0].sampler || !clip->channels[0].sampler->input) {
        return MODELIO_GLB_MALFORMED;
    }
    keys = clip->channels[0].sampler->input->count;
    if (keys < 2 || keys > MODELIO_MOTION_KEYS || clip->channels_count > doc->skins->joints_count*2) {
        return MODELIO_GLB_LIMIT;
    }
    count = keys*doc->skins->joints_count;
    if (remaining < sizeof(*motion) || count > (remaining-sizeof(*motion))/sizeof(*motion->poses)) {
        return MODELIO_GLB_LIMIT;
    }
    motion = (modelio_gltf_motion *)calloc(1,sizeof(*motion));
    if (!motion) {
        return MODELIO_GLB_MEMORY;
    }
    motion->clip_count = doc->animations_count;
    motion->joint_count = doc->skins->joints_count;
    motion->key_count = keys;
    status = skin_joints(doc, bin, motion->joints);
    if (status == MODELIO_GLB_OK) {
        motion->poses = (modelio_gltf_pose *)malloc(count*sizeof(*motion->poses));
        if (!motion->poses) {
            status = MODELIO_GLB_MEMORY;
        }
    }
    for (i = 0; status == MODELIO_GLB_OK && i < count; ++i) {
        const modelio_gltf_joint *joint = motion->joints + i%motion->joint_count;
        memcpy(motion->poses[i].translation, joint->translation, sizeof(joint->translation));
        memcpy(motion->poses[i].rotation, joint->rotation, sizeof(joint->rotation));
    }
    for (i = 0; status == MODELIO_GLB_OK && i < clip->channels_count; ++i) {
        status = motion_track(doc, bin, clip->channels+i, mask, motion, i == 0);
    }
    if (status != MODELIO_GLB_OK) {
        modelio_gltf_motion_free(motion);
        return status;
    }
    *out = motion;
    return MODELIO_GLB_OK;
}


/* EN/RU: Contract/Договор — gltf_motion.h. */
modelio_glb_status modelio_gltf_decode_motion(const void *data, size_t size,
    size_t index, size_t max_bytes, modelio_gltf_motion **out)
{
    const unsigned char *bytes = (const unsigned char *)data;
    modelio_glb_info info;
    GltfBudget budget;
    cgltf_data *doc = NULL;
    modelio_glb_status status;
    if (!out) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = skin_document(bytes,size,max_bytes,&info,&budget,&doc);
    if (status == MODELIO_GLB_OK) {
        status = motion_build(doc, bytes+info.bin_offset, info.bin_size, index, max_bytes-budget.used, out);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}
