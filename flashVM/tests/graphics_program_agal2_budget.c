/* Copyright (c) 2026 bhgv
 * EN: Version-specific token count and exact retained shader storage.
 * RU: Число команд по версии и точное удерживаемое хранилище шейдеров.
 */
#include "graphics_program_fixture.h"
#include <stdlib.h>

static const Operand zero = {0,0,0};
static const Operand one = {1,0,228};
static const Operand two = {1,1,228};
static const Operand temp = {2,0,228};
static const Operand scalar_x = {1,0,0};
static const Operand scalar_y = {1,0,85};

/* EN: One result depends on every instruction; fixture wire limits are
 * literal independent test values, not the decoder's macros.
 * RU: Результат зависит от каждой команды; границы независимы от декодера. */
static void make(Movie *m, unsigned int stage, unsigned int version, unsigned int count)
{
    unsigned int i;
    begin(m,stage);
    m->data[1] = (unsigned char)version;
    if (count == 1)
    {
        emit(m,0,3,0,15,one,zero);
    }
    else if (count > 1)
    {
        emit(m,0,2,0,15,one,zero);
        for (i = 2; i < count; ++i)
        {
            emit(m,1,2,0,15,temp,one);
        }
        emit(m,0,3,0,15,temp,zero);
    }
}

static FVM_Result admit(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,const Movie *v,const Movie *f)
{
    return fvm_graphics_program_upload_options(d,h,v->data,v->size,f->data,f->size,
        FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET);
}

static int result(FVM_GraphicsDevice *d,FVM_GraphicsHandle h,unsigned int stage,unsigned int expected)
{
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output;
    unsigned int i;
    memset(&input,0,sizeof(input));
    memset(&output,0,sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    for (i = 0; i < 4; ++i)
    {
        input.constants[0][i] = 1;
    }
    CHECK(fvm_graphics_program_run(d,h,(FVM_GraphicsShaderStage)stage,&input,&output) == FVM_OK);
    for (i = 0; i < 4; ++i)
    {
        CHECK(output.output[i] == (float)expected);
    }
    return 1;
}

static int usage(FVM_GraphicsDevice *d,unsigned long *bytes)
{
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(d,&info) == FVM_OK);
    *bytes = info.used_bytes;
    return 1;
}

/* EN: Test each boundary in both stages, and preserve the previous
 * program and byte accounting on failed uploads, including legacy gate.
 * RU: Проверить каждую границу обеих стадий; сохранить прежнюю программу
 * и учёт байтов при отказах, включая ограничение старого входа. */
static int matrix(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    static const unsigned int counts[] = {0,1,199,200,201,1023,1024,1025};
    Movie m[2], base[2];
    unsigned int stage,version,i;
    unsigned long before,after;
    make(base,0,1,1);
    make(base+1,1,1,1);
    for (stage = 0; stage < 2; ++stage)
    {
        for (version = 1; version <= 2; ++version)
        {
            for (i = 0; i < sizeof(counts)/sizeof(counts[0]); ++i)
            {
                unsigned int n = counts[i];
                int valid = n && n <= (version == 1 ? 200U : 1024U);
                m[1-stage] = base[1-stage];
                make(&m[stage],stage,version,n);
                CHECK(admit(d,h,base,base+1) == FVM_OK && usage(d,&before));
                CHECK(admit(d,h,m,m+1) == (valid ? FVM_OK : FVM_INVALID_ARGUMENT));
                CHECK(usage(d,&after));
                CHECK(after == before + (valid ? (n-1)*sizeof(AgalInstruction) : 0));
                CHECK(result(d,h,stage,valid && n > 1 ? n-1 : 1));
                if (version == 2)
                {
                    CHECK(upload(d,h,m,m+1) == FVM_UNSUPPORTED);
                    CHECK(usage(d,&before) && before == after);
                }
            }
        }
    }
    return 1;
}

/* EN: A jump beyond 8-bit range reaches the final record. The inactive
 * body contains a division by zero; if selected it must report failure.
 * RU: Переход за диапазон 8 бит достигает последней команды; неактивное
 * тело содержит деление на ноль, при выборе получается отказ. */
static int long_flow(FVM_GraphicsDevice *d,FVM_GraphicsHandle h)
{
    Movie v,f;
    FVM_GraphicsShaderInputs input;
    FVM_GraphicsShaderOutputs output, saved;
    unsigned int i;
    char *source;
    size_t bytes;
    make(&v,0,1,1);
    begin(&f,1);
    f.data[1] = 2;
    emit(&f,30,0,0,0,scalar_x,scalar_y);
    for (i = 1; i < 1022; ++i)
    {
        emit(&f,4,2,0,15,one,two);
    }
    emit(&f,33,0,0,0,zero,zero);
    emit(&f,0,3,0,15,one,zero);
    CHECK(admit(d,h,&v,&f) == FVM_OK);
    memset(&input,0,sizeof(input));
    memset(&output,0,sizeof(output));
    input.struct_size = sizeof(input);
    output.struct_size = sizeof(output);
    input.constants[0][0] = 1;
    input.constants[0][1] = 2;
    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_OK);
    CHECK(output.output[0] == 1 && output.output[1] == 2);
    saved = output;
    input.constants[0][1] = 1;
    CHECK(fvm_graphics_program_run(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,&input,&output) == FVM_INVALID_ARGUMENT);
    CHECK(!memcmp(&saved,&output,sizeof(output)));
    CHECK(fvm_graphics_program_glsl(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,FVM_GRAPHICS_GLSL_120,
        NULL,0,&bytes) == FVM_OK && bytes > 32768);
    source = (char *)malloc(bytes);
    CHECK(source != NULL);
    CHECK(fvm_graphics_program_glsl(d,h,FVM_GRAPHICS_SHADER_FRAGMENT,FVM_GRAPHICS_GLSL_120,
        source,bytes,&bytes) == FVM_OK);
    CHECK(strstr(source,"if ((") && strstr(source,"gl_FragColor.xyzw = fvm_value.xyzw;"));
    free(source);
    return 1;
}

/* EN: Test the actual retained budget one byte below and at the exact
 * maximum pair, shrink, token stability and disposal/context loss.
 * RU: Проверить бюджет на байт ниже и точно на границе большой пары,
 * уменьшение, устойчивость токена и удаление/потерю контекста. */
static int budget(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d = NULL;
    FVM_GraphicsHandle h,buffer,current;
    Movie v,f,small[2];
    unsigned long empty,large,small_bytes,bytes;
    unsigned int i;
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d) == FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h) == FVM_OK && usage(d,&empty));
    make(small,0,1,1);
    make(small+1,1,1,1);
    make(&v,0,2,1024);
    make(&f,1,2,1024);
    CHECK(admit(d,h,small,small+1) == FVM_OK && usage(d,&small_bytes));
    CHECK(small_bytes == empty + 2*sizeof(AgalInstruction));
    CHECK(admit(d,h,&v,&f) == FVM_OK && usage(d,&large));
    CHECK(large == empty + 2048*sizeof(AgalInstruction));
    CHECK(fvm_graphics_program_dispose(d,h) == FVM_OK && usage(d,&bytes) && !bytes);
    fvm_graphics_device_destroy(d);
    for (i = 0; i < 2; ++i)
    {
        config.byte_limit = large - 1 + i;
        CHECK(fvm_graphics_device_create_cpu(&config,&d) == FVM_OK);
        CHECK(fvm_graphics_program_create(d,&h) == FVM_OK);
        CHECK(admit(d,h,small,small+1) == FVM_OK && fvm_graphics_program_bind(d,h) == FVM_OK);
        CHECK(fvm_graphics_buffer_create(d,1,&buffer) == FVM_OK);
        CHECK(admit(d,h,&v,&f) == FVM_OUT_OF_MEMORY);
        CHECK(usage(d,&bytes) && bytes == small_bytes + 1);
        CHECK(result(d,h,0,1));
        CHECK(fvm_graphics_buffer_dispose(d,buffer) == FVM_OK);
        CHECK(admit(d,h,&v,&f) == (i ? FVM_OK : FVM_OUT_OF_MEMORY));
        CHECK(usage(d,&bytes) && bytes == (i ? large : small_bytes));
        CHECK(result(d,h,1,i ? 1023 : 1));
        CHECK(fvm_graphics_program_get_bound(d,&current) == FVM_OK && current.token == h.token);
        CHECK(admit(d,h,small,small+1) == FVM_OK && usage(d,&bytes) && bytes == small_bytes);
        CHECK(fvm_graphics_device_lose(d) == FVM_OK && usage(d,&bytes) && !bytes);
        fvm_graphics_device_destroy(d);
    }
    return 1;
}

static int test(void)
{
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *d = NULL;
    FVM_GraphicsHandle h;
    CHECK(FVM_GRAPHICS_AGAL_MAX_SHADER_BYTES == 4807U && FVM_GRAPHICS_AGAL2_MAX_SHADER_BYTES == 24583U);
    CHECK(fvm_graphics_device_config_init(&config) == FVM_OK);
    CHECK(fvm_graphics_device_create_cpu(&config,&d) == FVM_OK);
    CHECK(fvm_graphics_program_create(d,&h) == FVM_OK);
    CHECK(matrix(d,h) && long_flow(d,h) && budget());
    fvm_graphics_device_destroy(d);
    puts("PASS AGAL2 32 token boundaries, 1024-record flow, exact storage and budget rollback");
    return 1;
}

int main(void)
{
    return test() ? EXIT_SUCCESS : EXIT_FAILURE;
}
