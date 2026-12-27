/* Copyright (c) 2026 bhgv
 * EN: Allocate and upload an original triangle's typed buffers, without drawing.
 * RU: Выделить и загрузить типизированные буферы своего треугольника, без рисования.
 */
#include "flashvm/graphics_vertex.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Build a CPU device, upload exact little-endian binary32 XY positions
 * and uint16 indices, inspect layout and release all resources.
 * RU: Создать CPU-устройство, загрузить точные little-endian binary32 XY
 * и uint16-индексы, проверить разметку и освободить все ресурсы. */
int main(void)
{
    /* EN: (-1,-1), (1,-1), (0,1) in clip coordinates. No draw call yet.
     * RU: (-1,-1), (1,-1), (0,1) в clip-координатах. Пока без рисования. */
    const unsigned char positions[] = {
        0, 0, 128, 191, 0, 0, 128, 191,
        0, 0, 128, 63, 0, 0, 128, 191,
        0, 0, 0, 0, 0, 0, 128, 63
    };
    const unsigned char indices[] = {0, 0, 1, 0, 2, 0};
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = NULL;
    FVM_GraphicsHandle vertex;
    FVM_GraphicsHandle index;
    FVM_GraphicsBufferInfo vi;
    FVM_GraphicsBufferInfo ii;
    FVM_GraphicsDeviceInfo state;
    FVM_GraphicsShaderInputs input; /* Register snapshot / Снимок регистров. */
    unsigned char last_index[2]; /* One packed index / Один плотный индекс. */
    int passed;
    vi.struct_size = sizeof(vi);
    ii.struct_size = sizeof(ii);
    state.struct_size = sizeof(state);
    input.struct_size = sizeof(input); /* Admit the fixed record / Допустить точную запись. */
    passed = fvm_graphics_device_config_init(&config) == FVM_OK &&
        fvm_graphics_device_create_cpu(&config, &device) == FVM_OK &&
        fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, &vertex) == FVM_OK &&
        fvm_graphics_buffer_upload_elements(device, vertex, 0, 3, positions, sizeof(positions)) == FVM_OK &&
        fvm_graphics_buffer_create_typed(device, FVM_GRAPHICS_BUFFER_INDEX_U16, 3, 1, &index) == FVM_OK &&
        fvm_graphics_buffer_upload_elements(device, index, 0, 3, indices, sizeof(indices)) == FVM_OK &&
        fvm_graphics_buffer_info(device, vertex, &vi) == FVM_OK &&
        fvm_graphics_buffer_info(device, index, &ii) == FVM_OK &&
        vi.bytes == sizeof(positions) && ii.bytes == sizeof(indices) &&
        /* EN: Assign XY to va0 and read the last index without a provider pointer.
         * RU: Связать XY с va0 и читать последний индекс без указателя провайдера. */
        fvm_graphics_vertex_bind(device, 0, vertex, 0, FVM_GRAPHICS_VERTEX_FLOAT_2) == FVM_OK &&
        fvm_graphics_buffer_read_elements(device, index, 2, 1, last_index, sizeof(last_index)) == FVM_OK &&
        /* EN: Use wire uint16 to fetch the corresponding vertex register.
         * RU: По wire uint16 прочитать регистр соответствующей вершины. */
        fvm_graphics_vertex_read(device, (size_t)last_index[0] + (size_t)last_index[1] * 256U,
            1U, &input) == FVM_OK &&
        input.attributes[0][0] == 0.0f && input.attributes[0][1] == 1.0f &&
        input.attributes[0][2] == 0.0f && input.attributes[0][3] == 1.0f;
    if (passed)
    {
        printf("vertex %lu x %u, %lu bytes\n", (unsigned long)vi.elements, vi.components, (unsigned long)vi.bytes);
        printf("index %lu, %lu bytes\n", (unsigned long)ii.elements, (unsigned long)ii.bytes);
        printf("va0 = (%.0f, %.0f, %.0f, %.0f)\n", input.attributes[0][0],
            input.attributes[0][1], input.attributes[0][2], input.attributes[0][3]);
        /* EN: Disposing the vertex also clears its weak binding.
         * RU: Удаление вершины снимает также слабую привязку. */
        passed = fvm_graphics_buffer_dispose(device, index) == FVM_OK &&
            fvm_graphics_buffer_dispose(device, vertex) == FVM_OK &&
            fvm_graphics_device_info(device, &state) == FVM_OK && !state.used_bytes && !state.buffers;
    }
    if (passed)
    {
        puts("disposed: 0 bytes");
    }
    else
    {
        fputs("Unable to create, upload or dispose geometry buffers.\n", stderr);
    }
    fvm_graphics_device_destroy(device);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
