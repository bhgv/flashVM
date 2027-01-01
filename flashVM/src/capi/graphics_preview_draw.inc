/* Copyright (c) 2027 bhgv
 * EN: Fast CPU traversal for the private preview shader. Fully inside
 * triangles go straight to the reference rasterizer with identical charges.
 * RU: Быстрый обход CPU для шейдера просмотра. Внутренние треугольники
 * передаются штатному растеризатору с неизменным учётом работы.
 */


/* EN: Match one full identity MOV from attribute slot to register zero of kind.
 * RU: Сверить полный MOV из атрибута slot в нулевой регистр типа kind. */
static int preview_mov(const AgalInstruction *op, unsigned int slot, unsigned int kind)
{
    return op->opcode == AGAL_MOV && op->type == kind && !op->reg && op->mask == AGAL_ALL &&
        op->a.type == AGAL_ATTRIBUTE && op->a.reg == slot && !op->a.indirect &&
        op->a.swizzle == FVM_DRAW_XYZW;
}


/* EN: Require exactly the fixed preview vertex and fragment pair on device.
 * RU: Требовать точную пару шейдеров предпросмотра на устройстве device. */
static int preview_program(FVM_GraphicsDevice *device)
{
    FVM_GraphicsHandle handle;
    const DeviceBuffer *entry;
    const GraphicsProgram *program;
    if (fvm_graphics_program_get_bound(device, &handle) != FVM_OK)
    {
        return 0;
    }
    entry = fvm_graphics_program_entry(device, handle);
    program = entry ? (const GraphicsProgram *)entry->local : NULL;
    return program && program->ready && program->vertex.version == AGAL_VERSION &&
        program->vertex.count == 2U && preview_mov(program->vertex.code, 0, AGAL_OUTPUT) &&
        preview_mov(program->vertex.code+1, 1, AGAL_VARYING) && direct_color_program(device, handle);
}


/* EN: Read a finite binary32 lane from p in the mesh packer's byte order.
 * RU: Прочитать конечный binary32 из p в порядке байтов упаковщика сетки. */
static int preview_lane(const unsigned char *p, double *out)
{
    uint32_t bits = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    float value;
    memcpy(&value, &bits, sizeof(value));
    if (!(value >= -FLT_MAX && value <= FLT_MAX))
    {
        return 0;
    }
    *out = value;
    return 1;
}


/* EN: Convert only boundary-crossing vertices v to the full shared clip input.
 * The original binary32 lanes are exactly representable in double.
 * RU: Только для границ преобразовать v в полный вход общего отсекателя.
 * Исходные binary32 точно представимы в double. */
static FVM_Result preview_clip(FvmDrawTarget *target, const FvmDrawVertex *v)
{
    FVM_GraphicsShaderOutputs2 full[FVM_DRAW_TRIANGLE_VERTICES];
    unsigned int i, j;
    memset(full, 0, sizeof(full));
    for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
    {
        full[i].struct_size = sizeof(full[i]);
        for (j = 0; j < FVM_DRAW_VERTEX_LANES; ++j)
        {
            full[i].output[j] = (float)v[i].position[j];
            full[i].varyings[0][j] = (float)v[i].varying[0][j];
        }
    }
    return fvm_draw_clipped(target, full);
}


/* EN: Traverse count packed triangles in source order. The caller has
 * checked the exact buffer extent. Never skip cancellation or shader costs.
 * RU: Обойти count треугольников packed в исходном порядке. Вызывающий
 * уже проверил размер буфера. Сохранить остановку и стоимость шейдеров. */
static FVM_Result preview_triangles(FvmDrawTarget *target, const unsigned char *packed, size_t count)
{
    FvmDrawVertex v[FVM_DRAW_TRIANGLE_VERTICES];
    size_t t;
    memset(v, 0, sizeof(v));
    for (t = 0; t < count; ++t)
    {
        int inside = 1;
        unsigned int i, j;
        FVM_Result result = target->work ? target->work(target->work_state, 1U) : FVM_OK;
        if (result == FVM_OK)
        {
            result = fvm_draw_charge_shader(target, target->vertex_steps * FVM_DRAW_TRIANGLE_VERTICES, 0, 0);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        for (i = 0; i < FVM_DRAW_TRIANGLE_VERTICES; ++i)
        {
            double *p = v[i].position;
            for (j = 0; j < FVM_DRAW_VERTEX_LANES; ++j)
            {
                if (!preview_lane(packed+j*FVM_PREVIEW_LANE_BYTES, p+j) ||
                    !preview_lane(packed+(j+FVM_DRAW_VERTEX_LANES)*FVM_PREVIEW_LANE_BYTES,
                        v[i].varying[0]+j))
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            if (p[0] < -p[3] || p[0] > p[3] || p[1] < -p[3] || p[1] > p[3] ||
                p[2] < 0 || p[2] > p[3])
            {
                inside = 0;
            }
            packed += FVM_PREVIEW_PACKED_BYTES;
        }
        result = inside ? fvm_draw_raster(target, v, v+1, v+2) : preview_clip(target, v);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (target->device->renderer.cpu_draws != ULONG_MAX)
    {
        ++target->device->renderer.cpu_draws;
    }
    return FVM_OK;
}
