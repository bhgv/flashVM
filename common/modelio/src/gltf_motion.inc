/* Copyright (c) 2027 bhgv
 * EN: Checked animation sampling with the same BIN and palette rules as skins.
 * RU: Движение с теми же проверками BIN и палитры, что и у скелетных сеток.
 */
#include "modelio/gltf_motion.h"


/* EN/RU: Contract/Договор — gltf_motion.h. */
void modelio_gltf_motion_free(modelio_gltf_motion *motion)
{
    if (motion) {
        free(motion->curves);
        free(motion->poses);
        free(motion);
    }
}


/* EN: Merge channel clocks into a sorted set starting at zero. The bound
 * applies to distinct timestamps, including the initial hold.
 * RU: Слить времена каналов в упорядоченное множество с началом в нуле.
 * Лимит относится к разным меткам с учётом начальной паузы. */
static modelio_glb_status motion_times(const cgltf_data *doc, const unsigned char *bin,
    const cgltf_accessor *clock, modelio_gltf_motion *motion)
{
    GltfSpan times;
    size_t i, at = 0;
    float previous = -1;
    modelio_glb_status status;
    if (!clock || !clock->count) {
        return MODELIO_GLB_MALFORMED;
    }
    if (clock->count > MODELIO_MOTION_KEYS) {
        return MODELIO_GLB_LIMIT;
    }
    if (clock->component_type != cgltf_component_type_r_32f || clock->type != cgltf_type_scalar ||
        !clock->has_min || !clock->has_max) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    status = span(doc, bin, clock, sizeof(float), sizeof(float), 0, &times);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    for (i = 0; i < times.count; ++i) {
        float t;
        if (!read_floats(times.bytes+i*times.stride, &t, 1) || t < 0 || t <= previous ||
            (!i && t != clock->min[0])) {
            return MODELIO_GLB_MALFORMED;
        }
        previous = t;
        while (at < motion->key_count && motion->seconds[at] < t) {
            ++at;
        }
        if (at == motion->key_count || motion->seconds[at] != t) {
            if (motion->key_count == MODELIO_MOTION_KEYS) {
                return MODELIO_GLB_LIMIT;
            }
            if (at < motion->key_count) {
                memmove(motion->seconds+at+1, motion->seconds+at,
                    (motion->key_count-at)*sizeof(t));
            }
            motion->seconds[at] = t;
            ++motion->key_count;
        }
    }
    return previous == clock->max[0] ? MODELIO_GLB_OK : MODELIO_GLB_MALFORMED;
}


/* EN: Fill an inserted key strictly between two checked endpoints. For
 * rotations follow the shorter arc and normalize even for near-equal inputs.
 * RU: Вставить ключ строго между проверенными концами. Для поворотов
 * выбрать короткую дугу и нормализовать даже близкие кватернионы. */
static void motion_between(float *dst, const float *end, double u, int rotation)
{
    double dot = 0, length = 0;
    double left = 1-u, right = u;
    double values[4];
    size_t i;
    if (!rotation) {
        for (i = 0; i < 3; ++i) {
            dst[i] = (float)(left*dst[i]+right*end[i]);
        }
        return;
    }
    for (i = 0; i < 4; ++i) {
        dot += (double)dst[i]*end[i];
    }
    if (fabs(dot) < 0.9995) {
        const double angle = acos(fabs(dot));
        left = sin(angle*(1-u))/sin(angle);
        right = sin(angle*u)/sin(angle);
    }
    if (dot < 0) {
        right = -right;
    }
    for (i = 0; i < 4; ++i) {
        values[i] = left*dst[i]+right*end[i];
        length += values[i]*values[i];
    }
    length = sqrt(length);
    for (i = 0; i < 4; ++i) {
        dst[i] = (float)(values[i]/length);
    }
}


/* EN: Decode one original sample and reject invalid rotation lengths.
 * RU: Прочитать исходный ключ и проверить длину кватерниона. */
static int motion_key(const GltfSpan *samples, size_t index, size_t lanes, float *dst)
{
    double norm = 0;
    size_t k;
    if (!read_floats(samples->bytes+index*samples->stride, dst, lanes)) {
        return 0;
    }
    if (lanes == 4) {
        for (k = 0; k < lanes; ++k) {
            norm += (double)dst[k]*dst[k];
        }
        if (!(fabs(norm-1) <= MODELIO_SKIN_EPSILON)) {
            return 0;
        }
    }
    return 1;
}


#include "gltf_curve.inc"


/* EN: Apply a translation or unit quaternion column from channel. Record
 * written paths per joint in mask to reject duplicates before publication.
 * RU: Применить смещения или единичные кватернионы channel. В mask отметить
 * уже заданные свойства каждого сустава и исключить повторы до выдачи. */
static modelio_glb_status motion_track(const cgltf_data *doc, const unsigned char *bin,
    const cgltf_animation_channel *channel, unsigned char *mask, modelio_gltf_motion *motion)
{
    const cgltf_animation_sampler *sampler = channel->sampler;
    const cgltf_accessor *output;
    const int rotation = channel->target_path == cgltf_animation_path_type_rotation;
    const unsigned char flag = rotation ? MODELIO_STEP_ROTATION : MODELIO_STEP_TRANSLATION;
    const size_t lanes = rotation ? 4 : 3;
    size_t joint, i, key = 0;
    modelio_glb_status status;
    GltfSpan samples, times;
    int cubic;
    float start, next;
    if (!sampler || !sampler->input || !sampler->output || !channel->target_node) {
        return MODELIO_GLB_MALFORMED;
    }
    cubic = sampler->interpolation == cgltf_interpolation_type_cubic_spline;
    if ((!rotation && channel->target_path != cgltf_animation_path_type_translation) ||
        (!cubic && sampler->interpolation != cgltf_interpolation_type_linear &&
         sampler->interpolation != cgltf_interpolation_type_step)) {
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
    if (sampler->interpolation == cgltf_interpolation_type_step) {
        motion->step[joint] |= flag;
    }
    status = span(doc, bin, sampler->input, sizeof(float), sizeof(float), 0, &times);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    output = sampler->output;
    if (output->type != (rotation ? cgltf_type_vec4 : cgltf_type_vec3) ||
        output->component_type != cgltf_component_type_r_32f || output->count != times.count*(cubic ? 3u : 1u)) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    status = span(doc, bin, output, lanes*sizeof(float), sizeof(float), 0, &samples);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (cubic) {
        if (times.count < 2) {
            return MODELIO_GLB_MALFORMED;
        }
        motion->cubic[joint] |= flag;
    }
    if (!read_floats(times.bytes, &start, 1)) {
        return MODELIO_GLB_MALFORMED;
    }
    next = start;
    for (i = 0; i < motion->key_count; ++i) {
        modelio_gltf_pose *pose = motion->poses + i*motion->joint_count + joint;
        float *dst = rotation ? pose->rotation : pose->translation;
        const double t = motion->seconds[i];
        while (key+1 < times.count) {
            if (!read_floats(times.bytes+(key+1)*times.stride, &next, 1)) {
                return MODELIO_GLB_MALFORMED;
            }
            if (next > t) {
                break;
            }
            start = next;
            ++key;
        }
        if (cubic) {
            if (!motion_curve(&samples,key,lanes,dst,motion->curves+i*motion->joint_count+joint,
                    t,start,next)) {
                return MODELIO_GLB_MALFORMED;
            }
            continue;
        }
        if (!motion_key(&samples,key,lanes,dst)) {
            return MODELIO_GLB_MALFORMED;
        }
        if (t > start && key+1 < times.count && !(motion->step[joint] & flag)) {
            float end[4];
            if (!motion_key(&samples,key+1,lanes,end)) {
                return MODELIO_GLB_MALFORMED;
            }
            motion_between(dst,end,(t-start)/((double)next-start),rotation);
        }
    }
    return MODELIO_GLB_OK;
}


/* EN: Start from local bind transforms, then overlay the selected animation.
 * Charge the header first and the final number of poses after merging clocks.
 * RU: Наложить выбранное движение на локальную исходную позу. Учесть
 * заголовок сразу, число поз после объединения меток времени. */
static modelio_glb_status motion_build(const cgltf_data *doc, const unsigned char *bin,
    size_t size, size_t index, size_t remaining, modelio_gltf_motion **out)
{
    const cgltf_animation *clip;
    modelio_gltf_motion *motion;
    size_t count, i;
    size_t cell = sizeof(modelio_gltf_pose);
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
    if (clip->channels_count > doc->skins->joints_count*2 || remaining < sizeof(*motion)) {
        return MODELIO_GLB_LIMIT;
    }
    motion = (modelio_gltf_motion *)calloc(1,sizeof(*motion));
    if (!motion) {
        return MODELIO_GLB_MEMORY;
    }
    motion->clip_count = doc->animations_count;
    motion->joint_count = doc->skins->joints_count;
    motion->key_count = 1;
    for (i = 0; status == MODELIO_GLB_OK && i < clip->channels_count; ++i) {
        const cgltf_animation_sampler *sampler = clip->channels[i].sampler;
        if (sampler && sampler->interpolation == cgltf_interpolation_type_cubic_spline) {
            cell = sizeof(modelio_gltf_pose)+sizeof(modelio_gltf_curve);
        }
        status = sampler ? motion_times(doc, bin, sampler->input, motion) : MODELIO_GLB_MALFORMED;
    }
    count = motion->key_count*motion->joint_count;
    if (status == MODELIO_GLB_OK && (motion->key_count < 2 ||
        count > (remaining-sizeof(*motion))/cell)) {
        status = MODELIO_GLB_LIMIT;
    }
    if (status == MODELIO_GLB_OK) {
        status = skin_joints(doc, bin, motion->joints);
    }
    if (status == MODELIO_GLB_OK) {
        motion->poses = (modelio_gltf_pose *)malloc(count*sizeof(*motion->poses));
        if (!motion->poses) {
            status = MODELIO_GLB_MEMORY;
        }
    }
    if (status == MODELIO_GLB_OK && cell > sizeof(modelio_gltf_pose)) {
        motion->curves = (modelio_gltf_curve *)calloc(count,sizeof(*motion->curves));
        if (!motion->curves) {
            status = MODELIO_GLB_MEMORY;
        }
    }
    for (i = 0; status == MODELIO_GLB_OK && i < count; ++i) {
        const modelio_gltf_joint *joint = motion->joints + i%motion->joint_count;
        if (motion->curves) {
            motion->curves[i].magnitude = 1;
        }
        memcpy(motion->poses[i].translation, joint->translation, sizeof(joint->translation));
        memcpy(motion->poses[i].rotation, joint->rotation, sizeof(joint->rotation));
    }
    for (i = 0; status == MODELIO_GLB_OK && i < clip->channels_count; ++i) {
        status = motion_track(doc, bin, clip->channels+i, mask, motion);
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
