#define main vector_fixture_main
#include <stdio.h>
#include <stdlib.h>
#include "vector_paths.c"

#undef main


static void hit(FVM_Path *p, double x, double y, double width, int rule, int expected)
{
    int result = -1;
    if (!(fvm_path_hit_test(p, x, y, width, rule, &result) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(result == expected))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
}


/* EN: Put curved sides on both sides of the ray origin and retain endpoint contact.
 * RU: Разместить кривые по обе стороны от начала луча и сохранить касание вершины. */
static void curved_ray(FVM_Path *p)
{
    unsigned pass;
    for (pass = 0; pass < 2; ++pass)
    {
        add(p, FVM_PATH_MOVE, 10, 0, 0, 0, 0, 0);
        add(p, FVM_PATH_CUBIC, 20, 0, 20, 20, 10, 20);
        add(p, FVM_PATH_QUADRATIC, 0, 10, 10, 0, 0, 0);
        add(p, FVM_PATH_CLOSE, 0, 0, 0, 0, 0, 0);
        hit(p, 8, 10, 0, 0, 1);
        hit(p, 8, 10, 0, 1, pass == 0);
        hit(p, -1, 10, 0, 0, 0);
        hit(p, 21, 10, 0, 1, 0);
        hit(p, 10, -0.0000005, 0, 0, 1);
        hit(p, 10, -0.000002, 0, 0, 0);
    }
}


int main(void)
{
    FVM_Path *p = 0;
    int result;
    if (!(fvm_path_create(&p) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    hit(p, 0, 0, 0, 0, 0);
    add(p, FVM_PATH_MOVE, 0, 0, 0, 0, 0, 0);
    hit(p, 0, 0, 0, 0, 0);
    rectangle(p, 0, 10);
    rectangle(p, 3, 7);
    hit(p, 1, 1, 0, 1, 1);
    hit(p, 5, 5, 0, 1, 0);
    hit(p, 5, 5, 0, 0, 1);
    hit(p, 11, 5, 0, 0, 0);
    hit(p, 0, 5, 0, 1, 1);
    hit(p, 10.5, 5, 2, 0, 1);
    hit(p, 12, 5, 2, 0, 0);
    fvm_path_destroy(p);
    if (!(fvm_path_create(&p) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    add(p, FVM_PATH_MOVE, 0, 0, 0, 0, 0, 0);
    add(p, FVM_PATH_QUADRATIC, 10, 20, 20, 0, 0, 0);
    hit(p, 10, 5, 0, 0, 1);
    hit(p, 10, 11, 0, 0, 0);
    hit(p, 10, 10, 1, 0, 1);
    hit(p, 10, 0, 1, 0, 0);
    fvm_path_destroy(p);
    if (!(fvm_path_create(&p) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    add(p, FVM_PATH_MOVE, 0, 0, 0, 0, 0, 0);
    add(p, FVM_PATH_CUBIC, 0, 10, 10, 10, 10, 0);
    hit(p, 5, 5, 0, 0, 1);
    hit(p, 5, 8, 0, 0, 0);
    hit(p, 5, 7.5, 1, 0, 1);
    fvm_path_destroy(p);
    if (!(fvm_path_create(&p) == FVM_OK))
    {
        return EXIT_FAILURE;
    }
    curved_ray(p);
    fvm_path_destroy(p);
    if (!(fvm_path_create(&p) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    add(p, FVM_PATH_MOVE, 1, 1, 0, 0, 0, 0);
    add(p, FVM_PATH_LINE, 9, 1, 0, 0, 0, 0);
    add(p, FVM_PATH_LINE, 1, 9, 0, 0, 0, 0);
    hit(p, 2, 2, 0, 0, 1);
    hit(p, 8, 8, 0, 0, 0);
    hit(p, 0.5, 1, 2, 0, 1);
    if (!(fvm_path_hit_test(p, HUGE_VAL, 0, 0, 0, &result) == FVM_INVALID_ARGUMENT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_path_hit_test(p, 0, 0, -1, 0, &result) == FVM_INVALID_ARGUMENT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_path_hit_test(p, 0, 0, 0, 2, &result) == FVM_INVALID_ARGUMENT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_path_hit_test(p, 0, 0, 0, 0, 0) == FVM_INVALID_ARGUMENT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_path_destroy(p);
    return 0;
}
