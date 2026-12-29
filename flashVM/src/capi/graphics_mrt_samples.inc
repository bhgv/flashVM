/* Copyright (c) 2026 bhgv
 * EN: Extended MRT state validation, sample import, metering and resolve.
 * RU: Проверка состояния MRT, импорт проб, учёт работы и усреднение.
 */


/* EN: Validate optional per-slot state and allocate no memory. Validate the
 * total temporary MSAA footprint before reading caller arrays. One sample
 * keeps the original transaction and its existing texture limits.
 * RU: Проверить параметры целей без выделения памяти. До чтения массивов
 * ограничить суммарную рабочую память MSAA. Одна проба сохраняет прежнюю
 * транзакцию и ограничения текстур. */
static FVM_Result mrt_options(MrtStorage *storage, unsigned int mask,
    const FVM_GraphicsMrtOptions *options, size_t depth_bytes)
{
    size_t total = depth_bytes;
    unsigned int i;
    const unsigned int count = options ? options->samples : FVM_GRAPHICS_REFERENCE_SAMPLE_1;
    if (options && (options->overrides & ~mask))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        MrtStorage *s = storage + i;
        const FVM_GraphicsMrtColor *color = options ? options->color + i : NULL;
        s->sample_bytes = s->span.bytes * count;
        if (color)
        {
            if ((unsigned int)color->blend > FVM_GRAPHICS_BLEND_FACTORS_LAST ||
                (color->color_mask & ~FVM_GRAPHICS_WRITE_ALL) ||
                (!(options->overrides & (1U << i)) && (color->blend || color->color_mask)) ||
                (color->load_samples != 0 && color->load_samples != 1))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (color->samples)
            {
                if (!s->entry || count == FVM_GRAPHICS_REFERENCE_SAMPLE_1 || color->sample_bytes != s->sample_bytes)
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            else if (color->sample_bytes || color->load_samples)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        if (s->entry && count > FVM_GRAPHICS_REFERENCE_SAMPLE_1)
        {
            if (total > FVM_GRAPHICS_MRT_SCRATCH_LIMIT ||
                s->sample_bytes > FVM_GRAPHICS_MRT_SCRATCH_LIMIT - total)
            {
                return FVM_OUT_OF_MEMORY;
            }
            total += s->sample_bytes;
            if (s->span.bytes > FVM_GRAPHICS_MRT_SCRATCH_LIMIT - total)
            {
                return FVM_OUT_OF_MEMORY;
            }
            total += s->span.bytes;
        }
    }
    return FVM_OK;
}


/* EN: Prepare one private level. Sample arrays are optional, owned by the
 * caller and never modified during import. The transaction frees all scratch.
 * RU: Подготовить уровень в рабочей памяти. Необязательные массивы принадлежат
 * вызывающему и при импорте не меняются. Транзакция освободит всю память. */
static FVM_Result mrt_import(FvmDrawTarget *target, MrtStorage *s, unsigned int slot)
{
    const FVM_GraphicsMrtColor *color = target->mrt ? target->mrt->color + slot : NULL;
    const size_t pixels = (size_t)s->span.width * s->span.height;
    const int half = s->entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F;
    const size_t stride = half ? FVM_GRAPHICS_RGBA16F_BYTES : FVM_REFERENCE_RGBA_BYTES;
    const unsigned char *original = (const unsigned char *)s->entry->native + s->span.offset;
    s->scratch = (unsigned char *)malloc(s->sample_bytes);
    if (!s->scratch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (target->sample_count > FVM_GRAPHICS_REFERENCE_SAMPLE_1)
    {
        s->resolved = (unsigned char *)malloc(s->span.bytes);
        if (!s->resolved)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (target->work)
        {
            FVM_Result status = target->work(target->work_state, pixels * target->sample_count);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (color && color->load_samples)
        {
            memcpy(s->scratch, color->samples, s->sample_bytes);
            if (half && !fvm_graphics_half_finite(s->scratch, s->sample_bytes))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else
        {
            memcpy(s->scratch, original, s->span.bytes);
            fvm_graphics_multisample_expand(s->scratch, pixels, target->sample_count, stride);
        }
    }
    else
    {
        memcpy(s->scratch, original, s->span.bytes);
    }
    if (slot)
    {
        target->extra_pixels[slot - 1U] = s->scratch;
    }
    else
    {
        target->pixels = s->scratch;
    }
    return FVM_OK;
}


/* EN: Perform all fallible resolves in private storage before any publication.
 * RU: Все потенциально ошибочные усреднения выполняются до публикации. */
static FVM_Result mrt_resolve(FvmDrawTarget *target, MrtStorage *storage)
{
    const size_t pixels = (size_t)target->width * target->height;
    unsigned int i;
    for (i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++i)
    {
        MrtStorage *s = storage + i;
        if (!s->resolved)
        {
            continue;
        }
        if (target->work)
        {
            FVM_Result status = target->work(target->work_state, pixels * target->sample_count);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (s->entry->encoding == FVM_GRAPHICS_TEXTURE_RGBA16F)
        {
            FVM_Result status = fvm_graphics_multisample_resolve_half(s->scratch, s->resolved,
                pixels, target->sample_count);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        else
        {
            fvm_graphics_multisample_resolve(s->scratch, s->resolved, pixels, target->sample_count);
        }
    }
    return FVM_OK;
}
