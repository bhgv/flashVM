/* Copyright (c) 2027 bhgv
 * EN: Check a generated two-clip GLB rig through the actual native decoders.
 * RU: Проверить сгенерированный GLB с двумя клипами нативным декодером.
 */
#include "modelio/gltf_skin.h"
#include "modelio/gltf_motion.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#define RIG_BUDGET (128u * 1024u * 1024u)


/* EN: Reject malformed or unrepresentable count arguments.
 * RU: Отклонить неверные или непредставимые аргументы количества. */
static size_t count(const char *text, size_t limit)
{
    char *end = NULL;
    unsigned long value;
    if (!text || text[0] < '0' || text[0] > '9')
    {
        return 0;
    }
    errno = 0;
    value = strtoul(text, &end, 10);
    return !errno && !*end && value <= limit ? (size_t)value : 0;
}


/* EN: Keep source bytes alive until the skin (which borrows image data) is freed.
 * RU: Удерживать исходные байты до освобождения skin, заимствующего изображение. */
int main(int argc, char **argv)
{
    FILE *file = NULL;
    unsigned char *data = NULL;
    modelio_gltf_skin *skin = NULL;
    modelio_gltf_motion *motion = NULL;
    size_t triangles, joints, index;
    long length;
    int result = 1;
    if (argc != 4 || !(triangles = count(argv[2], RIG_BUDGET / 3)) ||
        !(joints = count(argv[3], MODELIO_SKIN_JOINTS)))
    {
        fprintf(stderr, "usage: %s rig.glb triangles joints\n", argv[0]);
        return 2;
    }
    file = fopen(argv[1], "rb");
    if (!file || fseek(file, 0, SEEK_END) || (length = ftell(file)) <= 0 ||
        (unsigned long)length > RIG_BUDGET || fseek(file, 0, SEEK_SET))
    {
        goto finish;
    }
    data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, file) != (size_t)length ||
        modelio_gltf_decode_skin(data, (size_t)length, RIG_BUDGET, &skin) != MODELIO_GLB_OK ||
        skin->joint_count != joints || skin->mesh->index_count != triangles * 3)
    {
        goto finish;
    }
    for (index = 0; index < 2; ++index)
    {
        if (modelio_gltf_decode_motion(data, (size_t)length, index, RIG_BUDGET, &motion) != MODELIO_GLB_OK ||
            motion->joint_count != joints || motion->clip_count != 2 || motion->key_count != 49 ||
            motion->seconds[0] != 0 || motion->seconds[48] != 2)
        {
            goto finish;
        }
        printf("PASS native GLB clip %lu: %lu joints, %lu keys, %.1f seconds\n",
            (unsigned long)index, (unsigned long)joints, (unsigned long)motion->key_count,
            motion->seconds[48]);
        modelio_gltf_motion_free(motion);
        motion = NULL;
    }
    printf("PASS native GLB skin: %lu triangles\n", (unsigned long)triangles);
    result = 0;
finish:
    modelio_gltf_motion_free(motion);
    modelio_gltf_skin_free(skin);
    free(data);
    if (file)
    {
        fclose(file);
    }
    if (result)
    {
        fprintf(stderr, "GLB rig or animation check failed: %s\n", argv[1]);
    }
    return result;
}
