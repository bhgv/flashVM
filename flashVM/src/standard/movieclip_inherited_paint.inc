/* Copyright (c) 2027 bhgv
 * EN: Combine inherited colors and prepare display rendering.
 * RU: Объединять унаследованные цвета и готовить отрисовку сцены.
 */


/* Linear RGBA transform inherited through the display-object hierarchy. */
struct ColorAffine
{
    double multiply[4]; /* Per-channel red/green/blue/alpha multipliers. */
    double add[4];      /* Per-channel red/green/blue/alpha offsets. */


    /* Initialize a neutral parent transform for root rendering. */
    ColorAffine()
    {
        for (unsigned int i = 0; i < 4; ++i)
        {
            multiply[i] = 1;
            add[i] = 0;
        }
    }
};


/* Compose authored color terms and mutable alpha with the parent's RGBA transform. */
FVM_Result display_color(FVM_Context *c, FVM_Object *o, FVM_Object *data, const ColorAffine &parent, ColorAffine &out)
{
    ColorAffine local;
    double alpha = 100;
    FVM_Result r = numeric(c, o, "_alpha", alpha);
    if (r != FVM_OK)
    {
        return r;
    }
    /* Preserve the affine alpha coefficient; clamp the final rendered channel instead. */
    local.multiply[3] = alpha / 100;
    if (data->properties.find("swf_color") != data->properties.end())
    {
        FVM_Object *record = 0;
        r = private_object(data, "swf_color", record);
        if (r != FVM_OK)
        {
            return r;
        }
        const char *multipliers[] = {"rm", "gm", "bm"};
        const char *offsets[] = {"ra", "ga", "ba", "aa"};
        for (unsigned int i = 0; i < 3; ++i)
        {
            r = numeric(c, record, multipliers[i], local.multiply[i]);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        for (unsigned int i = 0; i < 4; ++i)
        {
            r = numeric(c, record, offsets[i], local.add[i]);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        out.multiply[i] = parent.multiply[i] * local.multiply[i];
        out.add[i] = parent.multiply[i] * local.add[i] + parent.add[i];
    }
    return FVM_OK;
}


/* Compose ancestor color transforms when the host renders a subtree in world coordinates. */
FVM_Result ancestor_color(FVM_Context *c, FVM_Object *o, ColorAffine &out)
{ /* [GC:] Borrow ancestor edges under the caller's render barrier while getters can run. */
    fvm_detail::vector<FVM_Object *> ancestors;
    /* [GC:] Traverse protected parent edges without adding persistent host roots. */
    for (FVM_Object *p = parent(o); p; p = parent(p))
    {
        if (p->owner != c || ancestors.size() >= 64 || p == o)
        {
            return FVM_INVALID_ARGUMENT;
        }
        /* [GC:] Retain the fixed traversal order until all inherited color terms are read. */
        ancestors.push_back(p);
    }
    for (size_t i = ancestors.size(); i; --i)
    { /* [GC:] Validate this ancestor's private display-state edge before reading its color. */
        FVM_Object *data = 0;
        FVM_Result r = state(ancestors[i - 1], data);
        if (r != FVM_OK)
        {
            return r;
        }
        ColorAffine next;
        r = display_color(c, ancestors[i - 1], data, out, next);
        if (r != FVM_OK)
        {
            return r;
        }
        out = next;
    }
    return FVM_OK;
}


/* Clamp a computed color component before converting it to an unsigned byte. */
unsigned char component(double value)
{
    if (!(value > 0))
    {
        return 0;
    }
    if (value >= 255)
    {
        return 255;
    }
    return (unsigned char)(value + 0.5);
}


/* Apply the composed transform to one straight-alpha vector paint color. */
FVM_RasterColor color(double rgb, double alpha, const ColorAffine &transform)
{
    unsigned long packed = packed_rgb(rgb);
    const double values[] = {
        (double)((packed >> 16) & 255), (double)((packed >> 8) & 255), (double)(packed & 255), alpha * 255 / 100};
    FVM_RasterColor result;
    result.r = component(values[0] * transform.multiply[0] + transform.add[0]);
    result.g = component(values[1] * transform.multiply[1] + transform.add[1]);
    result.b = component(values[2] * transform.multiply[2] + transform.add[2]);
    result.a = component(values[3] * transform.multiply[3] + transform.add[3]);
    return result;
}


/* Apply render-only bitmap position snapping without modifying script-visible transforms. */
FVM_Result bitmap_snap(FVM_Object *data, FVM_Affine &world)
{
    Properties::iterator i = data->properties.find("bitmap_attachment");
    if (i == data->properties.end())
    {
        return FVM_OK;
    }
    if (i->second.type != FVM_VALUE_NUMBER ||
        !(i->second.number == 0 || i->second.number == 1 || i->second.number == 2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool snap = i->second.number == 1 ||
                (i->second.number == 0 && world.xx == 1 && world.yy == 1 && world.xy == 0 && world.yx == 0);
    if (snap)
    {
        world.x0 = std::floor(world.x0 + 0.5);
        world.y0 = std::floor(world.y0 + 0.5);
    }
    return FVM_OK;
}


#include "movieclip_text_hits.inc"
#include "movieclip_text_render.inc"
#include "movieclip_render_children.inc"
#include "movieclip_script_mask_render.inc"
#include "movieclip_scale_grid.inc"
#include "movieclip_spatial_render.inc"
#include "movieclip_viewport_render.inc"

#include "movieclip_vector_paints.inc"
#include "movieclip_preview_vector.inc"

#include "movieclip_desktop_capture.inc"
