/* Copyright (c) 2026 bhgv
 * EN: C consumer tests for strict STEP probing and optional native memory exchange.
 * RU: C-тесты проверки STEP и необязательного нативного обмена в памяти.
 */
#include "modelio/step.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* EN: Fail the current test without aborting. / RU: Отказ текущего теста. */
#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "STEP test line %d: %s\n", __LINE__, #expr); \
        return 0; \
    } \
} while (0)

static const modelio_step_limits normal = { 8192, 16384, 100, 1024, 16, 512 }; /* Test bounds / лимиты. */
static const char header_format[] = /* Original fixture header / собственный заголовок. */
    "ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION(('ModelIO memory test'),'2;1');\n"
    "FILE_NAME('modelio.stp','2026-12-28T00:00:00',('bhgv'),('bhgv'),'modelio','STEPcode','');\n"
    "FILE_SCHEMA(('%s'));\nENDSEC;\nDATA;\n%s\nENDSEC;\nEND-ISO-10303-21;\n";
static const char cylinder[] = /* Original exact geometry with forward references / геометрия. */
    "#5=CYLINDRICAL_SURFACE('cylinder',#4,25.);\n"
    "#1=CARTESIAN_POINT('origin',(0.,0.,0.));\n"
    "#2=DIRECTION('axis',(0.,0.,1.));\n"
    "#3=DIRECTION('x',(1.,0.,0.));\n"
    "#4=AXIS2_PLACEMENT_3D('placement',#1,#2,#3);\n"
    "#6=CARTESIAN_POINT('px',(1.,0.,0.));\n"
    "#7=CARTESIAN_POINT('py',(0.,1.,0.));\n"
    "#8=CARTESIAN_POINT('pz',(0.,0.,1.));\n"
    "#9=POLY_LOOP('',(#1,#7,#6));#10=FACE_OUTER_BOUND('',#9,.T.);#11=FACE('',(#10));\n"
    "#12=POLY_LOOP('',(#1,#6,#8));#13=FACE_OUTER_BOUND('',#12,.T.);#14=FACE('',(#13));\n"
    "#15=POLY_LOOP('',(#6,#7,#8));#16=FACE_OUTER_BOUND('',#15,.T.);#17=FACE('',(#16));\n"
    "#18=POLY_LOOP('',(#7,#1,#8));#19=FACE_OUTER_BOUND('',#18,.T.);#20=FACE('',(#19));\n"
    "#21=CLOSED_SHELL('',(#11,#14,#17,#20));#22=FACETED_BREP('tetrahedron',#21);";
static const char *names[] = { /* Same schema names as vendored profiles / имена схем. */
    "CONFIG_CONTROL_DESIGN",
    "AP203_CONFIGURATION_CONTROLLED_3D_DESIGN_OF_MECHANICAL_PARTS_AND_ASSEMBLIES_MIM_LF",
    "AUTOMOTIVE_DESIGN",
    "AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF"
};


/* EN: Create one in-memory original fixture; return its exact byte length or zero on failure.
 * RU: Создать собственную фикстуру в памяти; вернуть длину байт или ноль при отказе.
 */
static size_t fixture(char *buf, size_t capacity, const char *name, const char *data)
{
    int n = snprintf(buf, capacity, header_format, name, data);
    if (n < 0 || (size_t)n >= capacity) {
        return 0;
    }
    return (size_t)n;
}


/* EN: Assert expected structural failure without altering any caller output.
 * RU: Проверить ожидаемый отказ структуры без изменения выходного значения.
 */
static int reject(const char *data, size_t n, const modelio_step_limits *lim, modelio_step_status expected)
{
    modelio_step_info info = { MODELIO_STEP_AP242, 99, 99 };
    CHECK(modelio_step_probe(data, n, lim, &info) == expected);
    CHECK(info.profile == MODELIO_STEP_AP242 && info.instance_count == 99 && info.largest_id == 99);
    return 1;
}


/* EN: Exercise schema routing, strict grammar, IDs, nesting, byte/token limits.
 * RU: Проверить выбор схемы, строгую грамматику, ID, вложенность и лимиты.
 */
static int structural(void)
{
    char buf[8192];
    size_t i;
    size_t n;
    modelio_step_limits lim;
    modelio_step_info info;
    for (i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        n = fixture(buf, sizeof(buf), names[i], cylinder);
        CHECK(n && modelio_step_probe(buf, n, &normal, &info) == MODELIO_STEP_OK);
        CHECK(info.profile == (modelio_step_profile)(i + 1) && info.instance_count == 22 && info.largest_id == 22);
    }
    n = fixture(buf, sizeof(buf), names[0], "/* #9999 */#8=CARTESIAN_POINT('a''#700',(1.,2.,3.));");
    CHECK(n && modelio_step_probe(buf, n, &normal, &info) == MODELIO_STEP_OK);
    CHECK(info.instance_count == 1 && info.largest_id == 8);
    n = fixture(buf, sizeof(buf), names[0], "#1=(A(1) B(TYPED((2,3))));");
    CHECK(n && modelio_step_probe(buf, n, &normal, &info) == MODELIO_STEP_OK);
    n = fixture(buf, sizeof(buf), names[0], "#1=A(#2);");
    CHECK(n && reject(buf, n, &normal, MODELIO_STEP_MALFORMED));
    n = fixture(buf, sizeof(buf), names[0], "#1=A();#01=B();");
    CHECK(n && reject(buf, n, &normal, MODELIO_STEP_MALFORMED));
    n = fixture(buf, sizeof(buf), names[0], "#0=A();");
    CHECK(n && reject(buf, n, &normal, MODELIO_STEP_MALFORMED));
    n = fixture(buf, sizeof(buf), names[0], "#1025=A();");
    CHECK(n && reject(buf, n, &normal, MODELIO_STEP_LIMIT));
    n = fixture(buf, sizeof(buf), names[0], "#1=A(1E+);");
    CHECK(n && reject(buf, n, &normal, MODELIO_STEP_MALFORMED));
    n = fixture(buf, sizeof(buf), "UNKNOWN_SCHEMA", cylinder);
    CHECK(n && reject(buf, n, &normal, MODELIO_STEP_UNSUPPORTED));
    n = fixture(buf, sizeof(buf), names[0], cylinder);
    CHECK(n && reject(buf, n - 2, &normal, MODELIO_STEP_MALFORMED));
    buf[n++] = 'X';
    CHECK(reject(buf, n, &normal, MODELIO_STEP_MALFORMED));
    --n;
    lim = normal;
    lim.max_input_bytes = n - 1;
    CHECK(reject(buf, n, &lim, MODELIO_STEP_LIMIT));
    lim = normal;
    lim.max_instances = 21;
    CHECK(reject(buf, n, &lim, MODELIO_STEP_LIMIT));
    lim = normal;
    lim.max_depth = 1;
    CHECK(reject(buf, n, &lim, MODELIO_STEP_LIMIT));
    lim = normal;
    lim.max_token_bytes = 12;
    CHECK(reject(buf, n, &lim, MODELIO_STEP_LIMIT));
    lim = normal;
    lim.max_entity_id = MODELIO_STEP_ID_CEILING + 1;
    CHECK(reject(buf, n, &lim, MODELIO_STEP_ARGUMENT));
    n = fixture(buf, sizeof(buf), names[0], "");
    CHECK(n && modelio_step_probe(buf, n, &normal, &info) == MODELIO_STEP_OK);
    CHECK(info.instance_count == 0 && info.largest_id == 0);
    return 1;
}

#ifdef MODELIO_TEST_NATIVE

/* EN: Read/write candidate profile twice, preserve entity values and exact topology references.
 * RU: Дважды прочитать и записать профиль, сохранить значения и ссылки топологии.
 */
static int exchange(void)
{
    char buf[8192];
    char *text;
    void *first;
    void *second;
    size_t n;
    size_t first_size;
    size_t second_size;
    size_t i;
    modelio_step_status status;
    modelio_step_info info;
    modelio_step_limits lim;
    for (i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        n = fixture(buf, sizeof(buf), names[i], cylinder);
        CHECK(n);
        first = buf;
        first_size = 99;
        status = modelio_step_transcode(buf, n, &normal, &first, &first_size, &info);
        if (!modelio_step_profile_enabled((modelio_step_profile)(i + 1))) {
            CHECK(status == MODELIO_STEP_UNSUPPORTED && first == buf && first_size == 99);
            continue;
        }
        CHECK(status == MODELIO_STEP_OK && first != buf && first_size > 0);
        CHECK(info.profile == (modelio_step_profile)(i + 1) && info.instance_count == 22);
        text = (char *)malloc(first_size + 1);
        CHECK(text != NULL);
        memcpy(text, first, first_size);
        text[first_size] = '\0';
        /* EN: Check the authored time, not the current second.
         * RU: Проверить исходное время, а не текущую секунду. */
        CHECK(strstr(text, "'2026-12-28T00:00:00'") != NULL);
        CHECK(strstr(text, "CYLINDRICAL_SURFACE('cylinder',#4,25.") != NULL);
        CHECK(strstr(text, "AXIS2_PLACEMENT_3D('placement',#1,#2,#3)") != NULL);
        CHECK(strstr(text, "FACETED_BREP('tetrahedron',#21)") != NULL);
        CHECK(strstr(text, "CLOSED_SHELL('',(#11,#14,#17,#20))") != NULL);
        free(text);
        CHECK(modelio_step_transcode(first, first_size, &normal, &second, &second_size, &info) == MODELIO_STEP_OK);
        CHECK(info.instance_count == 22 && info.largest_id == 22 && second_size == first_size);
        CHECK(memcmp(first, second, first_size) == 0);
        modelio_step_free(second);
        modelio_step_free(first);
        lim = normal;
        lim.max_output_bytes = 5;
        first = buf;
        first_size = 99;
        CHECK(modelio_step_transcode(buf, n, &lim, &first, &first_size, NULL) == MODELIO_STEP_LIMIT);
        CHECK(first == buf && first_size == 99);
    }
    n = fixture(buf, sizeof(buf), names[0], "#1=NO_SUCH_STEP_ENTITY();");
    if (modelio_step_profile_enabled(MODELIO_STEP_AP203)) {
        first = buf;
        first_size = 99;
        CHECK(modelio_step_transcode(buf, n, &normal, &first, &first_size, NULL) == MODELIO_STEP_CODEC);
        CHECK(first == buf && first_size == 99);
    }
    modelio_step_free(NULL);
    return 1;
}
#endif


/* EN: Report failure with nonzero exit; no assertions. / RU: Ненулевой код при отказе. */
int main(void)
{
    if (!structural()) {
        return 1;
    }
#ifdef MODELIO_TEST_NATIVE
    if (!exchange()) {
        return 2;
    }
#endif
    puts("PASS STEP probe and configured memory exchange");
    return 0;
}
