/* Copyright (c) 2027 bhgv
 * [GC:] EN: BitmapData methods and their stable callback order, included in bitmap.cpp.
 * RU: Методы BitmapData и стабильный порядок функций для подключения в bitmap.cpp.
 */


/* Read/write pixels after argument coercion, preserving alpha for setPixel. */
template <unsigned Operation>


/* Execute clone/dispose/getPixel/getPixel32/setPixel/setPixel32/fillRect without exposing pointers.
 */
FVM_Result method(FVM_Context *c, FVM_Object *self, unsigned n, const FVM_Value *args, FVM_Value *out, void *u)
{
    fvm_value_undefined(out);
    FVM_BitmapState *s = state(self);
    if (!s || s->disposed)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    if (Operation == 0)
    {
        FVM_Object *klass = 0;
        FVM_Result r = captured_class(c, u, "BitmapData", klass);
        if (r != FVM_OK)
        {
            return r;
        }
        return attach(c, klass, copy_storage(*s), out);
    }
    if (Operation == 1)
    {
        fvm_detail::vector<unsigned char> empty;
        s->pixels.swap(empty);
        fvm_detail::vector<FvmPreviewVertex> no_mesh;
        s->preview_vertices.swap(no_mesh);
        fvm_detail::vector<uint32_t> no_corner_points, no_first_corners;
        s->preview_corner_points.swap(no_corner_points);
        s->preview_first_corners.swap(no_first_corners);
        fvm_detail::vector<FvmPreviewProjected> no_projection;
        s->preview_projection.swap(no_projection);
        s->skin.reset();
        s->preview_revision = 0;
        s->width = s->height = 0;
        s->disposed = true;
        delete s->locked_picture;
        s->locked_picture = 0;
        return FVM_OK;
    }
    if (Operation == 9)
    {
        FVM_BitmapRegion region;
        FVM_Result r = fvm_bitmap_region_read(c,n,args,region);
        double from = 0, to = 0;
        if (r == FVM_OK)
        {
            r = numeric_argument(c,n,args,3,from);
        }
        if (r == FVM_OK)
        {
            r = numeric_argument(c,n,args,4,to);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        r = fvm_bitmap_region_channels(*self,region,word(from),word(to),0,0);
        if (r == FVM_INVALID_ARGUMENT)
        {
            fvm_value_number(out,-1);
            return FVM_OK;
        }
        return r;
    }
    if (Operation == 8)
    {
        FVM_Object *rect = 0, *transform = 0;
        FVM_Result r = object_argument(c, n, args, 0, rect);
        const char *names[] = {"x", "y", "width", "height"};
        double box[4], channels[8];
        if (r == FVM_OK)
        {
            r = numbers(c, rect, names, 4, box);
        }
        if (r == FVM_OK)
        {
            r = object_argument(c, n, args, 1, transform);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (!fvm_color_transform_values(c, transform, channels))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (s->disposed)
        {
            fvm_value_number(out, -1);
            return FVM_OK;
        }
        if (!(box[2] > 0 && box[3] > 0))
        {
            return FVM_OK;
        }
        double left = std::floor(box[0]), top = std::floor(box[1]);
        double right = std::floor(box[0] + box[2]), bottom = std::floor(box[1] + box[3]);
        if (left < 0)
        {
            left = 0;
        }
        if (top < 0)
        {
            top = 0;
        }
        if (right > s->width)
        {
            right = s->width;
        }
        if (bottom > s->height)
        {
            bottom = s->height;
        }
        if (!(left < right && top < bottom))
        {
            return FVM_OK;
        }
        for (unsigned y = (unsigned)top; y < (unsigned)bottom; ++y)
        {
            for (unsigned x = (unsigned)left; x < (unsigned)right; ++x)
            {
                unsigned char *p = s->pixels.begin() + ((size_t)y * s->width + x) * 4;
                for (unsigned channel = 0; channel < 4; ++channel)
                {
                    double value = p[channel] * channels[channel] + channels[channel + 4];
                    p[channel] = !(value > 0) ? 0 : value >= 255 ? 255 : (unsigned char)value;
                }
                if (!s->transparent)
                {
                    p[3] = 255;
                }
            }
        }
        return FVM_OK;
    }
    if (Operation == 7)
    {
        double dx = 0, dy = 0;
        FVM_Result r = numeric_argument(c, n, args, 0, dx);
        if (r == FVM_OK)
        {
            r = numeric_argument(c, n, args, 1, dy);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (s->disposed)
        {
            fvm_value_number(out, -1);
            return FVM_OK;
        }
        dx = dx < 0 ? std::ceil(dx) : std::floor(dx);
        dy = dy < 0 ? std::ceil(dy) : std::floor(dy);
        if (!(dx > -(double)s->width && dx < s->width && dy > -(double)s->height && dy < s->height))
        {
            return FVM_OK;
        }
        int shift_x = (int)dx, shift_y = (int)dy;
        /* Read the original image throughout; overlap must not smear adjacent pixels.
         * Allocate before mutation so allocation failure leaves the bitmap unchanged. */
        fvm_detail::vector<unsigned char> original(s->pixels);
        for (unsigned y = 0; y < s->height; ++y)
        {
            for (unsigned x = 0; x < s->width; ++x)
            {
                int source_x = (int)x - shift_x, source_y = (int)y - shift_y;
                if (source_x >= 0 && source_x < (int)s->width && source_y >= 0 && source_y < (int)s->height)
                {
                    std::memcpy(s->pixels.begin() + ((size_t)y * s->width + x) * 4,
                                original.begin() + ((size_t)source_y * s->width + source_x) * 4,
                                4);
                }
            }
        }
        return FVM_OK;
    }
    if (Operation == 6)
    {
        FVM_Object *rect = 0;
        FVM_Result r = object_argument(c, n, args, 0, rect);
        const char *names[] = {"x", "y", "width", "height"};
        double box[4], color = 0;
        if (r == FVM_OK)
        {
            r = numbers(c, rect, names, 4, box);
        }
        if (r == FVM_OK)
        {
            r = numeric_argument(c, n, args, 1, color);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (s->disposed)
        {
            fvm_value_number(out, -1);
            return FVM_OK;
        }
        if (!(box[2] > 0 && box[3] > 0))
        {
            return FVM_OK;
        }
        double left = std::floor(box[0]), top = std::floor(box[1]);
        double right = std::floor(box[0] + box[2]), bottom = std::floor(box[1] + box[3]);
        if (left < 0)
        {
            left = 0;
        }
        if (top < 0)
        {
            top = 0;
        }
        if (right > s->width)
        {
            right = s->width;
        }
        if (bottom > s->height)
        {
            bottom = s->height;
        }
        if (!(left < right && top < bottom))
        {
            return FVM_OK;
        }
        for (unsigned y = (unsigned)top; y < (unsigned)bottom; ++y)
        {
            for (unsigned x = (unsigned)left; x < (unsigned)right; ++x)
            {
                pixel(s, (size_t)y * s->width + x, word(color));
            }
        }
        return FVM_OK;
    }
    double x = 0, y = 0, color = 0;
    FVM_Result r = numeric_argument(c, n, args, 0, x);
    if (r == FVM_OK)
    {
        r = numeric_argument(c, n, args, 1, y);
    }
    if (r == FVM_OK && Operation >= 4)
    {
        r = numeric_argument(c, n, args, 2, color);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (s->disposed)
    {
        fvm_value_number(out, -1);
        return FVM_OK;
    }
    x = x < 0 ? std::ceil(x) : std::floor(x);
    y = y < 0 ? std::ceil(y) : std::floor(y);
    if (!(x >= 0 && x < s->width && y >= 0 && y < s->height))
    {
        if (Operation < 4)
        {
            fvm_value_number(out, 0);
        }
        return FVM_OK;
    }
    size_t index = (size_t)y * s->width + (size_t)x;
    unsigned char *p = s->pixels.begin() + index * 4;
    if (Operation < 4)
    {
        unsigned long rgb = ((unsigned long)p[0] << 16) | ((unsigned long)p[1] << 8) | p[2];
        unsigned long value = Operation == 3 ? rgb | ((unsigned long)p[3] << 24) : rgb;
        /* AVM1 exposes getPixel32 as signed Int32 even though input colors wrap as Uint32. */
        fvm_value_number(out, value >= 2147483648UL ? (double)value - 4294967296.0 : (double)value);
    }
    else
    {
        unsigned long argb = word(color);
        if (Operation == 4)
        {
            argb = (argb & 0xffffffUL) | ((unsigned long)p[3] << 24);
        }
        pixel(s, index, argb);
    }
    return FVM_OK;
}

const char *const properties[] = {"width", "height", "transparent", "rectangle"};
const FVM_NativeFunction getters[] = {get<0>, get<1>, get<2>, get<3>};
const char *const methods[] = {"clone",      "dispose",     "getPixel",     "getPixel32",         "setPixel",
                               "setPixel32", "fillRect",    "scroll",       "colorTransform",     "copyChannel",
                               "copyPixels", "draw",        "floodFill",    "getColorBoundsRect", "threshold",
                               "merge",      "paletteMap",  "hitTest",      "applyFilter",        "generateFilterRect",
                               "noise",      "perlinNoise", "pixelDissolve"};
const FVM_NativeFunction callbacks[] = {method<0>,
                                        method<1>,
                                        method<2>,
                                        method<3>,
                                        method<4>,
                                        method<5>,
                                        method<6>,
                                        method<7>,
                                        method<8>,
                                        method<9>,
                                        fvm_bitmap_copy_pixels,
                                        fvm_bitmap_draw,
                                        fvm_bitmap_flood_fill,
                                        fvm_bitmap_color_bounds,
                                        fvm_bitmap_threshold,
                                        fvm_bitmap_merge,
                                        fvm_bitmap_palette_map,
                                        fvm_bitmap_hit_test,
                                        fvm_bitmap_apply_filter,
                                        fvm_bitmap_filter_rect,
                                        fvm_bitmap_noise,
                                        fvm_bitmap_perlin_noise,
                                        fvm_bitmap_pixel_dissolve};
