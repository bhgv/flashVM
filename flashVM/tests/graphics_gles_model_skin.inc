/* Copyright (c) 2027 bhgv
 * EN: A connected grid above the U16 corner range with five weights per point.
 * RU: Связная сетка за границей 16-битного индекса угла и пятью весами на точку.
 */


/* EN: Alternate the last joint's translation. Every frame must show the expected
 * green probe and uncover the previous one, with only one VBO upload in total.
 * RU: Чередовать смещение последнего сустава. Проверять зелёный пиксель и освобождение
 * прежней позиции на каждом шаге. За все показы нужна лишь одна загрузка VBO. */
bool weighted_grid(const FvmGl *gl, FvmGlesPreview &cache)
{
    fvm_gles_preview_release(gl, cache);
    const unsigned int columns = 128;
    const unsigned int rows = 96;
    FvmBitmapSkin skin;
    skin.revision = 1;
    skin.bones = FVM_SKIN_BONES;
    skin.palette.resize(skin.bones);
    for (size_t i = 0; i < skin.bones; ++i)
    {
        const SkinTransform identity = {{1,0,0,0,1,0,0,0,1,0,0,0,0,0,0}};
        skin.palette[i] = identity;
    }
    for (unsigned int y = 0; y <= rows; ++y)
    {
        for (unsigned int x = 0; x <= columns; ++x)
        {
            FvmSkinPoint p = {{0,0,0}, {0,0.125,1,0.125,2,0.125,3,0.125,63,0.5},10};
            p.rest[0] = static_cast<double>(x)/columns-0.5;
            p.rest[1] = static_cast<double>(y)/rows-0.5;
            skin.points.push_back(p);
            if (x < columns && y < rows)
            {
                const size_t a = y*(columns+1)+x;
                const size_t b = a+columns+1;
                const FvmSkinFace left = {{a,a+1,b},0x00ff00};
                const FvmSkinFace right = {{b,a+1,b+1},0x00ff00};
                skin.faces.push_back(left);
                skin.faces.push_back(right);
            }
        }
    }
    const FvmSkinBox box = {{-0.5,-0.5,0},{0.5,0.5,0}};
    for (size_t offset = 0; offset < skin.faces.size(); offset += FVM_SKIN_BATCH)
    {
        skin.boxes.push_back(box);
    }
    unsigned char pixels[Edge*Edge*4U];
    const FvmPreviewCamera camera = {{{1,0,0,0},{0,1,0,0},{0,0,1,0}},8,16,16};
    const size_t count = skin.faces.size()*3;
    fvm_detail::vector<FvmPreviewVertex> unused(count);
    const unsigned int frames = 120;
    for (unsigned int i = 0; i < frames; ++i)
    {
        const bool right = i % 2 != 0;
        skin.palette.back().v[12] = right ? 2 : 0;
        if (!fvm_gles_preview_draw(gl,cache,unused.begin(),count,camera,Edge,Edge,true,pixels,
            false,0,0,0,&skin) || !green(pixels,right ? 24 : 16,16) ||
            pixels[4*(16*Edge+(right ? 16 : 24))+3] || cache.skin_uploads != 1)
        {
            std::fprintf(stderr,"Skin grid frame %u failed\n",i);
            return false;
        }
    }
    if (cache.palette_uploads != frames || cache.skin_draws != frames || cache.skin_uploads != 1)
    {
        return false;
    }
    /* EN: Keep the last weighted pose. Alternate plain and skinned VAOs,
     * filled and wire modes, without uploading another bone or mesh.
     * RU: Оставить последнюю позу. Чередовать VAO обычной сетки и скелета,
     * каркас и заливку без новой загрузки костей и вершин скелета. */
    for (size_t i = 0; i < skin.boxes.size(); ++i)
    {
        skin.boxes[i].low[0] += 1;
        skin.boxes[i].high[0] += 1;
    }
    FvmPreviewRect region = {0, 0, 0, 0};
    const unsigned long samples = fvm_preview::skin_samples(skin, camera, Edge, Edge, true, region);
    if (samples != 3UL * (12 + 12 + 2) * skin.faces.size() ||
        region.left != 18 || region.right != 30 || region.top != 10 || region.bottom != 22)
    {
        return false;
    }
    for (unsigned int pass = 0; pass < 3; ++pass)
    {
        if (!fvm_gles_preview_draw(gl, cache, unused.begin(), count, camera, Edge, Edge,
            true, pixels, true, &region, 0, 0, &skin))
        {
            return false;
        }
        unsigned int hits = 0;
        for (size_t i = 0; i < Edge * Edge; ++i)
        {
            const unsigned char *p = pixels + i * 4;
            if (p[3])
            {
                if (p[0] != 123 || p[1] != 230 || p[2] != 237 || p[3] != 255 ||
                    i % Edge < region.left || i % Edge >= region.right ||
                    i / Edge < region.top || i / Edge >= region.bottom)
                {
                    return false;
                }
                ++hits;
            }
        }
        if (!hits || !fvm_gles_preview_draw(gl, cache, Model, 6, camera, Edge, Edge, true, pixels, true) ||
            !fvm_gles_preview_draw(gl, cache, unused.begin(), count, camera, Edge, Edge,
                true, pixels, false, 0, 0, 0, &skin) || !green(pixels, 24, 16))
        {
            return false;
        }
    }
    skin.boxes.pop_back();
    if (fvm_preview::skin_samples(skin, camera, Edge, Edge, true, region) <= FVM_GRAPHICS_DRAW_MAX_SAMPLES)
    {
        return false;
    }
    std::printf("Skin grid %lu points, %lu triangles, %lu draws, %lu uploads\n",
        static_cast<unsigned long>(skin.points.size()),static_cast<unsigned long>(skin.faces.size()),
        static_cast<unsigned long>(cache.skin_draws),static_cast<unsigned long>(cache.skin_uploads));
    return cache.skin_draws == frames + 6 && cache.skin_uploads == 1 && cache.palette_uploads == frames;
}
