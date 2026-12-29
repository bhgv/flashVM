#include <stdio.h>
#include <stdlib.h>
#include "path_style_hit_fixture.hpp"


/* EN: An irrelevant curve at either end must preserve the real cap at the other end.
 * RU: Отсечение далёкой кривой не должно убирать настоящий торец на другом конце. */
static void check_remote_curve(bool first)
{
    FVM_Path *path = 0;
    if (fvm_path_create(&path) != FVM_OK ||
        hit_add(path, FVM_PATH_MOVE, first ? 1030 : 0, 0) != FVM_OK ||
        (first && hit_add(path, FVM_PATH_CUBIC, 1060, -30, 1060, 30, 1000, 0) != FVM_OK) ||
        hit_add(path, FVM_PATH_LINE, first ? 0 : 1000, 0) != FVM_OK ||
        (!first && hit_add(path, FVM_PATH_CUBIC, 1060, 30, 1060, -30, 1030, 0) != FVM_OK))
    {
        fprintf(stderr, "Could not build the remote-curve cap fixture\n");
        exit(EXIT_FAILURE);
    }
    if (!selected_hit(path, -1.5, 1, FVM_STROKE_CAP_SQUARE, FVM_STROKE_JOIN_MITER) ||
        selected_hit(path, -1.5, 1, FVM_STROKE_CAP_BUTT, FVM_STROKE_JOIN_MITER))
    {
        fprintf(stderr, "A remote curve changed the selected cap at the other endpoint\n");
        exit(EXIT_FAILURE);
    }
    fvm_path_destroy(path);
}


int main()
{
    check_remote_curve(false);
    check_remote_curve(true);
    for (unsigned degree = 2; degree <= 3; ++degree)
    {
        for (unsigned cap = 0; cap < 3; ++cap)
        {
            for (unsigned join = 0; join < 2; ++join)
            {
                FVM_Path *p = 0;
                if (!(fvm_path_create(&p) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(hit_add(p, FVM_PATH_MOVE, 2, 8) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (degree == 2)
                {
                    if (!(hit_add(p, FVM_PATH_QUADRATIC, 8, 8, 14, 8) == FVM_OK))
                    {
                        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                        exit(EXIT_FAILURE);
                    }
                }
                else
                {
                    if (!(hit_add(p, FVM_PATH_CUBIC, 6, 8, 10, 8, 14, 8) == FVM_OK))
                    {
                        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                        exit(EXIT_FAILURE);
                    }
                }
                if (!(selected_hit(p, 1, 8, cap, join) == (cap != 1)))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(selected_hit(p, .1, 6.1, cap, join) == (cap == 2)))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(selected_hit(p, 8, 9.9, cap, join)))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                fvm_path_destroy(p);
                if (!(fvm_path_create(&p) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(hit_add(p, FVM_PATH_MOVE, 0, 0) == FVM_OK))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (degree == 2)
                {
                    if (!(hit_add(p, FVM_PATH_QUADRATIC, 8, 16, 16, 0) == FVM_OK))
                    {
                        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                        exit(EXIT_FAILURE);
                    }
                }
                else
                {
                    if (!(hit_add(p, FVM_PATH_CUBIC, 0, 16, 16, 16, 16, 0) == FVM_OK))
                    {
                        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                        exit(EXIT_FAILURE);
                    }
                }
                if (!(selected_hit(p, 8, degree == 2 ? 8 : 12, cap, join)))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                if (!(!selected_hit(p, 8, 20, cap, join)))
                {
                    fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
                    exit(EXIT_FAILURE);
                }
                fvm_path_destroy(p);
            }
        }
    }
    return 0;
}
