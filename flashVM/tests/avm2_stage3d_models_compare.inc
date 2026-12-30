/* Copyright (c) 2026 bhgv
 * EN: Compare the two fixed OBJ rasters on independent CPU and GLES paths.
 * RU: Сопоставление двух заданных OBJ на независимых путях CPU и GLES.
 */


/* EN: Read one little-endian D24 value with stencil in the fourth byte.
 * RU: Прочитать значение D24 младшим байтом вперёд без четвёртого байта S8. */
unsigned int z24(const unsigned char *p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16);
}


/* EN: Accept only local variation at a neighbouring silhouette or material
 * edge. Depth of equally coloured pixels is checked separately.
 * RU: Допускать только локальное изменение на силуэте или стыке материалов.
 * Для одинакового цвета отдельно проверяется глубина. */
bool adjacent(const Frame &frame, unsigned int i, unsigned int color)
{
    const unsigned int x = i % Side;
    const unsigned int y = i / Side;
    for (unsigned int row = y ? y-1 : y; row < Side && row <= y+1; ++row)
    {
        for (unsigned int column = x ? x-1 : x; column < Side && column <= x+1; ++column)
        {
            if (pixel(frame.rgba, column, row) == color)
            {
                return true;
            }
        }
    }
    return false;
}


/* EN: Compare full images. A few edge pixels can differ due to subpixel
 * snapping. No large depth delta or isolated colour change is admitted.
 * RU: Сопоставить весь кадр. Округление до субпикселя влияет на границы.
 * Запретить большие сдвиги глубины и одиночную смену цвета в глубине грани. */
bool equivalent(const Frame &gl, const Frame &cpu)
{
    const unsigned int edgeLimit = 8; /* Differences per 96x96 frame / Расхождения за кадр. */
    const unsigned int depthLimit = 32; /* Integer D24 units / Единицы D24. */
    unsigned int edges = 0;
    unsigned int maxDepth = 0;
    for (unsigned int i = 0; i < Side * Side; ++i)
    {
        const unsigned int a = pixel(gl.rgba, i % Side, i / Side);
        const unsigned int b = pixel(cpu.rgba, i % Side, i / Side);
        if (a != b)
        {
            CHECK(adjacent(cpu, i, a) && adjacent(gl, i, b));
            ++edges;
        }
        else
        {
            const unsigned int az = z24(gl.depth + i*4);
            const unsigned int bz = z24(cpu.depth + i*4);
            const unsigned int delta = az > bz ? az-bz : bz-az;
            if (delta > maxDepth)
            {
                maxDepth = delta;
            }
        }
    }
    std::printf("GLES vs CPU: %u edge pixels, max D24 delta %u\n", edges, maxDepth);
    return edges <= edgeLimit && maxDepth <= depthLimit;
}


/* [GC:] EN: Switch the same plane to CPU at the next event and redraw both
 * meshes. A policy switch must preserve the live Context3D and its serial.
 * RU: На следующем событии переключить тот же слой на CPU и повторить
 * рисование сеток. Смена режима должна сохранить Context3D и номер кадра. */
bool compareModels(FVM_Object *root, FVM_Object *plane, FVM_Object *device,
    const Mesh *meshes, const Frame *images, int policy)
{
    FVM_Context *context = root->owner;
    FVM_Stage3DRendererInfo info;
    info.struct_size = sizeof(info);
    FVM_Stage3DRendererInfo probe;
    probe.struct_size = sizeof(probe);
    CHECK(fvm_stage3d_probe_renderer(FVM_STAGE3D_GLES3, &probe) == FVM_OK);
    if (!probe.hardware) {
        CHECK(fvm_stage3d_switch_renderer(context, 0, FVM_STAGE3D_GLES3) == FVM_UNSUPPORTED);
        CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK && info.gles_draws == 4 && info.gles);
    }
    CHECK(fvm_stage3d_switch_renderer(context, 0, FVM_STAGE3D_CPU) == FVM_OK);
    CHECK(load_object(plane, PlaneContext) == device);
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK && !info.gles);
    Frame cpu;
    for (unsigned int i = 0; i < 2; ++i)
    {
        CHECK(draw(root, device, meshes[i], false) && capture(context, 5+i, cpu));
        CHECK(equivalent(images[i], cpu));
    }
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK);
    CHECK(info.cpu_draws == 2 && info.gles_draws == 4);
    CHECK(fvm_stage3d_set_renderer(context, policy) == FVM_OK);
    CHECK(fvm_stage3d_switch_renderer(context, 0, policy) == FVM_OK);
    CHECK(load_object(plane, PlaneContext) == device);
    CHECK(fvm_stage3d_renderer_info(context, 0, &info) == FVM_OK && info.gles);
    return true;
}
