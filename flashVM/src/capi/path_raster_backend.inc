/* Copyright (c) 2026 bhgv
 * EN: Draw the validated path into the requested raster surface.
 * RU: Растеризация проверенного пути на заданной поверхности.
 */
#ifdef FVM_HAS_AGG
    try
    {
        agg::path_storage path;
        for (size_t i = 0; i < p->commands.size(); ++i)
        {
            const FVM_PathCommand &c = p->commands[i];
            switch (c.verb)
            {
            case FVM_PATH_MOVE:
                path.move_to(c.x[0], c.y[0]);
                break;
            case FVM_PATH_LINE:
                path.line_to(c.x[0], c.y[0]);
                break;
            case FVM_PATH_QUADRATIC:
                path.curve3(c.x[0], c.y[0], c.x[1], c.y[1]);
                break;
            case FVM_PATH_CUBIC:
                path.curve4(c.x[0], c.y[0], c.x[1], c.y[1], c.x[2], c.y[2]);
                break;
            case FVM_PATH_CLOSE:
                path.close_polygon();
                break;
            }
        }
        agg::conv_curve<agg::path_storage> curves(path);
        agg::rasterizer_scanline_aa<> ras;
        agg::scanline_u8 scanline;
        if (!antialias)
        {
            ras.gamma(agg::gamma_threshold(FVM_RENDER_BINARY_COVERAGE_THRESHOLD));
        }
        ras.clip_box(0, 0, s->width, s->height);
        ras.filling_rule(even_odd ? agg::fill_even_odd : agg::fill_non_zero);
        if (width > 0)
        {
            agg::conv_stroke<agg::conv_curve<agg::path_storage> > stroke(curves);
            stroke.width(width);
            stroke.line_join(join == FVM_STROKE_JOIN_MITER ? agg::miter_join :
                join == FVM_STROKE_JOIN_BEVEL ? agg::bevel_join : agg::round_join);
            stroke.miter_limit(miter_limit);
            const bool mixed_caps = cap.start != cap.end;
            stroke.line_cap(mixed_caps || cap.start == FVM_STROKE_CAP_BUTT ? agg::butt_cap
                            : cap.start == FVM_STROKE_CAP_SQUARE ? agg::square_cap
                                                           : agg::round_cap);
            ras.add_path(stroke);
            if (mixed_caps)
            {
                agg_add_asymmetric_caps(ras, curves, cap, width);
            }
        }
        else
        {
            ras.add_path(curves);
        }


        agg::rendering_buffer buffer(s->pixels, s->width, s->height, (int)s->stride);


        agg::pixfmt_rgba32_plain pixels(buffer);
        agg::renderer_base<agg::pixfmt_rgba32_plain> renderer(pixels);
        agg::render_scanlines_aa_solid(ras, scanline, renderer, agg::rgba8(color.r, color.g, color.b, color.a));
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
#elif defined(FVM_HAS_CAIRO)
    cairo_surface_t *image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, (int)s->width, (int)s->height);
    if (cairo_surface_status(image) != CAIRO_STATUS_SUCCESS)
    {
        cairo_surface_destroy(image);
        return FVM_OUT_OF_MEMORY;
    }
    unsigned char *data = cairo_image_surface_get_data(image);
    int stride = cairo_image_surface_get_stride(image);
    for (unsigned int y = 0; y < s->height; ++y)
    {
        for (unsigned int x = 0; x < s->width; ++x)
        {
            unsigned int pixel = packed_pixel(s->pixels + y * s->stride + x * 4);
            std::memcpy(data + y * stride + x * 4, &pixel, 4);
        }
    }
    cairo_surface_mark_dirty(image);
    cairo_t *cr = cairo_create(image);
    cairo_set_antialias(cr, antialias ? CAIRO_ANTIALIAS_DEFAULT : CAIRO_ANTIALIAS_NONE);
    double x = 0, y = 0, sx = 0, sy = 0;
    for (size_t i = 0; i < p->commands.size(); ++i)
    {
        const FVM_PathCommand &c = p->commands[i];
        switch (c.verb)
        {
        case FVM_PATH_MOVE:
            cairo_move_to(cr, c.x[0], c.y[0]);
            sx = c.x[0];
            sy = c.y[0];
            break;
        case FVM_PATH_LINE:
            cairo_line_to(cr, c.x[0], c.y[0]);
            break;
        case FVM_PATH_QUADRATIC:
            cairo_curve_to(cr,
                           x + 2 * (c.x[0] - x) / 3,
                           y + 2 * (c.y[0] - y) / 3,
                           c.x[1] + 2 * (c.x[0] - c.x[1]) / 3,
                           c.y[1] + 2 * (c.y[0] - c.y[1]) / 3,
                           c.x[1],
                           c.y[1]);
            break;
        case FVM_PATH_CUBIC:
            cairo_curve_to(cr, c.x[0], c.y[0], c.x[1], c.y[1], c.x[2], c.y[2]);
            break;
        case FVM_PATH_CLOSE:
            cairo_close_path(cr);
            break;
        }
        if (c.verb == FVM_PATH_CLOSE)
        {
            x = sx;
            y = sy;
        }
        else
        {
            unsigned int n = points(c.verb);
            x = c.x[n - 1];
            y = c.y[n - 1];
        }
    }
    cairo_set_source_rgba(cr, color.r / 255.0, color.g / 255.0, color.b / 255.0, color.a / 255.0);
    cairo_set_fill_rule(cr, even_odd ? CAIRO_FILL_RULE_EVEN_ODD : CAIRO_FILL_RULE_WINDING);
    cairo_status_t status = CAIRO_STATUS_SUCCESS;
    if (width > 0)
    {
        cairo_set_line_width(cr, width);
        const bool miter = join == FVM_STROKE_JOIN_MITER;
        const bool mixed_caps = cap.start != cap.end;
        cairo_set_line_cap(cr,
                           mixed_caps || cap.start == FVM_STROKE_CAP_BUTT ? CAIRO_LINE_CAP_BUTT
                           : cap.start == FVM_STROKE_CAP_SQUARE ? CAIRO_LINE_CAP_SQUARE
                                                          : CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(cr, miter || join == FVM_STROKE_JOIN_BEVEL ? CAIRO_LINE_JOIN_BEVEL : CAIRO_LINE_JOIN_ROUND);
        if (miter || mixed_caps)
        {
            status = cairo_stroke_selected(cr, width / 2, miter_limit, miter, cap);
        }
        else
        {
            cairo_stroke(cr);
        }
    }
    else
    {
        cairo_fill(cr);
    }
    if (status == CAIRO_STATUS_SUCCESS)
    {
        status = cairo_status(cr);
    }
    cairo_destroy(cr);
    if (status != CAIRO_STATUS_SUCCESS)
    {
        cairo_surface_destroy(image);
        return status == CAIRO_STATUS_NO_MEMORY ? FVM_OUT_OF_MEMORY : FVM_ERROR;
    }
    cairo_surface_flush(image);
    for (unsigned int y = 0; y < s->height; ++y)
    {
        for (unsigned int x = 0; x < s->width; ++x)
        {
            unsigned char *rgba = s->pixels + y * s->stride + x * 4;
            unsigned int pixel;
            std::memcpy(&pixel, data + y * stride + x * 4, 4);
            if (pixel == packed_pixel(rgba))
            {
                continue;
            }
            unsigned int a = pixel >> 24;
            rgba[3] = (unsigned char)a;
            for (unsigned int c = 0; c < 3; ++c)
            {
                unsigned int component = (pixel >> (16 - c * 8)) & 255;
                unsigned int straight = a ? (component * 255 + a / 2) / a : 0;
                rgba[c] = (unsigned char)(straight > 255 ? 255 : straight);
            }
        }
    }
    cairo_surface_destroy(image);
    return FVM_OK;
#else
    (void)color;
    return FVM_UNSUPPORTED;
#endif
