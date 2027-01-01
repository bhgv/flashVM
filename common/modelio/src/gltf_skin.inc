/* Copyright (c) 2027 bhgv
 * EN: Single-palette glTF decoder. Share the checked primitive spans, BIN
 * reader and allocation budget with the static mesh path in gltf_mesh.c.
 * RU: Декодер glTF с одной палитрой. Использует общую проверку диапазонов,
 * чтение BIN и учёт памяти статических сеток из gltf_mesh.c.
 */


/* EN: Check both scene roots and the identity mesh placement in doc. A skin
 * is only representable when all joints belong to its own hierarchy.
 * RU: Проверить оба корня сцены doc и единичное положение сетки.
 * Все кости должны принадлежать одной иерархии. */
static modelio_glb_status skin_roots(const cgltf_data *doc)
{
    const cgltf_node *mesh;
    const cgltf_node *root;
    const cgltf_skin *skin;
    const cgltf_scene *scene;
    if (doc->skins_count != 1 || doc->meshes_count != 1 ||
        doc->meshes[0].primitives_count != 1 || doc->scenes_count != 1 ||
        doc->scenes[0].nodes_count != 2 || doc->buffers_count != 1) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    skin = doc->skins;
    if (!skin->joints_count || skin->joints_count > MODELIO_SKIN_JOINTS) {
        return MODELIO_GLB_LIMIT;
    }
    if (doc->nodes_count != skin->joints_count + 1 || !skin->inverse_bind_matrices) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    root = skin->joints[0];
    scene = doc->scenes;
    mesh = scene->nodes[0] == root ? scene->nodes[1] : scene->nodes[0];
    if (!root || !mesh || (scene->nodes[0] != root && scene->nodes[1] != root) ||
        (skin->skeleton && skin->skeleton != root) || mesh->skin != skin ||
        mesh->mesh != doc->meshes || mesh->parent || mesh->children_count ||
        mesh->has_matrix || mesh->has_rotation || mesh->has_scale || mesh->has_translation) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    return MODELIO_GLB_OK;
}


/* EN: Require world times the supplied inverse to equal identity. The caller
 * has already proved that parent walks terminate. Reject non-finite products.
 * RU: Произведение мировой и обратной матриц должно быть единичным.
 * Цепочка родителей уже проверена. Отклонить неконечные произведения. */
static int skin_inverse(const cgltf_node *node, const unsigned char *source)
{
    float inverse[16], world[16];
    size_t i, j, k;
    if (!read_floats(source, inverse, 16)) {
        return 0;
    }
    cgltf_node_transform_world(node, world);
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            double value = 0;
            for (k = 0; k < 4; ++k) {
                value += (double)world[4*k+i] * inverse[4*j+k];
            }
            if (!(fabs(value - (i == j ? 1.0 : 0.0)) <= MODELIO_SKIN_EPSILON)) {
                return 0;
            }
        }
    }
    return 1;
}


/* EN: Copy local rigid transforms from doc to joints in palette order.
 * Validate the borrowed BIN matrices before publishing any joint.
 * RU: Перенести жёсткие преобразования из doc в joints по порядку палитры.
 * До публикации проверить заимствованные матрицы BIN. */
static modelio_glb_status skin_joints(const cgltf_data *doc, const unsigned char *bin,
    modelio_gltf_joint *joints)
{
    const cgltf_skin *skin = doc->skins;
    const cgltf_accessor *a = skin->inverse_bind_matrices;
    GltfSpan matrices;
    size_t i, j;
    modelio_glb_status status;
    if (a->type != cgltf_type_mat4 || a->component_type != cgltf_component_type_r_32f ||
        a->count != skin->joints_count) {
        return MODELIO_GLB_MALFORMED;
    }
    status = span(doc, bin, a, 16*sizeof(float), sizeof(float), 0, &matrices);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    for (i = 0; i < skin->joints_count; ++i) {
        const cgltf_node *node = skin->joints[i];
        modelio_gltf_joint *joint = joints + i;
        double norm = 0;
        if (!node || !node->name || !*node->name || strchr(node->name, '\\') ||
            node->mesh || node->skin || node->has_matrix || node->has_scale) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (strlen(node->name) >= MODELIO_SKIN_NAME) {
            return MODELIO_GLB_LIMIT;
        }
        joint->parent = -1;
        for (j = 0; j < i; ++j) {
            if (node == skin->joints[j] || !strcmp(node->name, joints[j].name)) {
                return MODELIO_GLB_MALFORMED;
            }
            if (node->parent == skin->joints[j]) {
                joint->parent = (int)j;
            }
        }
        if (i ? joint->parent < 0 : node->parent != NULL) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        for (j = 0; j < 4; ++j) {
            norm += (double)node->rotation[j] * node->rotation[j];
        }
        if (!(fabs(norm-1) <= MODELIO_SKIN_EPSILON) ||
            !skin_inverse(node, matrices.bytes + i*matrices.stride)) {
            return MODELIO_GLB_MALFORMED;
        }
        memcpy(joint->name, node->name, strlen(node->name)+1);
        memcpy(joint->translation, node->translation, sizeof(joint->translation));
        memcpy(joint->rotation, node->rotation, sizeof(joint->rotation));
    }
    return MODELIO_GLB_OK;
}


/* EN: Copy four influences per vertex from checked spans into result. Even
 * zero-weight lanes need valid joint indices. Return zero on malformed data.
 * RU: Перенести четыре веса на вершину в result. Проверить номера костей
 * даже при нулевом весе. При ошибке вернуть ноль. */
static int skin_weights(const GltfSpan *spans, modelio_gltf_skin *result)
{
    size_t i, j;
    const size_t width = spans[0].width / MODELIO_SKIN_LINKS;
    for (i = 0; i < spans[0].count; ++i) {
        modelio_gltf_influence *link = result->links+i;
        double sum = 0;
        if (!read_floats(spans[1].bytes + i*spans[1].stride, link->weight, MODELIO_SKIN_LINKS)) {
            return 0;
        }
        for (j = 0; j < MODELIO_SKIN_LINKS; ++j) {
            uint32_t id = read_uint(spans[0].bytes + i*spans[0].stride + width*j, width);
            if (id >= result->joint_count || link->weight[j] < 0 || link->weight[j] > 1) {
                return 0;
            }
            link->joint[j] = (unsigned char)id;
            sum += link->weight[j];
        }
        if (fabs(sum-1) > MODELIO_SKIN_EPSILON) {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: Release the owner's complete or partial result / Освободить полный или частичный результат. */
void modelio_gltf_skin_free(modelio_gltf_skin *skin)
{
    if (skin) {
        modelio_gltf_free(skin->mesh);
        free(skin->links);
        free(skin);
    }
}


/* EN: Assemble doc and its size-byte BIN into *out within the remaining
 * allocation budget. Keep all intermediate arrays private on failure.
 * RU: Собрать doc с BIN из size байт в *out с остатком бюджета remaining.
 * При ошибке освободить все промежуточные массивы. */
static modelio_glb_status skin_build(const cgltf_data *doc, const unsigned char *bin,
    size_t size, size_t remaining, modelio_gltf_skin **out)
{
    GltfSpan attrs[3], ind, links[2] = {{0}};
    const cgltf_primitive *primitive = NULL;
    modelio_gltf_skin *result;
    modelio_glb_status status = skin_roots(doc);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    status = primitive_spans(doc, bin, size, 0, 0, attrs, &ind, &primitive, links);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (links[0].count != attrs[0].count || links[1].count != attrs[0].count) {
        return MODELIO_GLB_MALFORMED;
    }
    if (remaining < sizeof(*result) ||
        attrs[0].count > (remaining-sizeof(*result))/sizeof(*result->links)) {
        return MODELIO_GLB_LIMIT;
    }
    remaining -= sizeof(*result) + attrs[0].count*sizeof(*result->links);
    result = (modelio_gltf_skin *)calloc(1, sizeof(*result));
    if (!result) {
        return MODELIO_GLB_MEMORY;
    }
    result->joint_count = doc->skins->joints_count;
    status = skin_joints(doc, bin, result->joints);
    if (status == MODELIO_GLB_OK) {
        result->links = (modelio_gltf_influence *)malloc(attrs[0].count*sizeof(*result->links));
        if (!result->links) {
            status = MODELIO_GLB_MEMORY;
        } else if (!skin_weights(links, result)) {
            status = MODELIO_GLB_MALFORMED;
        }
    }
    if (status == MODELIO_GLB_OK) {
        status = build_mesh(attrs, &ind, remaining, &result->mesh);
    }
    if (status != MODELIO_GLB_OK) {
        modelio_gltf_skin_free(result);
        return status;
    }
    if (primitive->material) {
        result->mesh->has_material = 1;
        result->mesh->material_index = (size_t)(primitive->material - doc->materials);
    }
    if (primitive->material && primitive->material->has_pbr_metallic_roughness) {
        const cgltf_texture_view *map =
            &primitive->material->pbr_metallic_roughness.base_color_texture;
        if (map->texture) {
            if (map->texcoord != 0 || !map->texture->image || !result->mesh->has_texcoords) {
                modelio_gltf_skin_free(result);
                return MODELIO_GLB_UNSUPPORTED;
            }
            status = modelio_gltf_locate_image(doc, bin, size,
                (size_t)(map->texture->image - doc->images), &result->image);
            if (status != MODELIO_GLB_OK) {
                modelio_gltf_skin_free(result);
                return status;
            }
        }
    }
    *out = result;
    return MODELIO_GLB_OK;
}


/* EN: Share the descriptor, host representation and budget checks of
 * both rig readers. Always initialize budget so the caller can clear it.
 * RU: Общие проверки описания, числового формата и бюджета обоих декодеров.
 * Всегда подготовить budget для очистки вызывающей стороной. */
static modelio_glb_status skin_document(const unsigned char *bytes, size_t size,
    size_t max_bytes, modelio_glb_info *info, GltfBudget *budget, cgltf_data **doc)
{
    modelio_glb_status status;
    const float one = 1.0f;
    uint32_t one_bits;
    memset(budget, 0, sizeof(*budget));
    budget->limit = max_bytes;
    status = modelio_glb_probe(bytes, size, info);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    if (!info->has_bin || sizeof(float) != 4 || FLT_RADIX != 2 ||
        FLT_MANT_DIG != 24 || FLT_MAX_EXP != 128) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    memcpy(&one_bits, &one, sizeof(one_bits));
    if (one_bits != UINT32_C(0x3f800000)) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    return modelio_gltf_parse(budget, (const char *)bytes + info->json_offset,
        info->json_size, MODELIO_GLTF_CHECK_SKIN, doc);
}


/* EN/RU: See the ownership and budget contract in gltf_skin.h.
 * RU: Владение и бюджет описаны в gltf_skin.h. */
modelio_glb_status modelio_gltf_decode_skin(const void *data, size_t size,
    size_t max_bytes, modelio_gltf_skin **out)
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
        status = skin_build(doc, bytes+info.bin_offset, info.bin_size, max_bytes-budget.used, out);
    }
    modelio_gltf_budget_clear(&budget);
    return status;
}
