/* Copyright (c) 2026 bhgv
 * EN: Standalone local half of the button tutorial.
 * RU: Автономная локальная часть учебника кнопки.
 */
#include "lesson.h" /* Shared lesson / Общий урок. */
#include <stdio.h>


/* EN: Accept two build products, the generated SWF and absolute DSO path.
 * RU: Принять два результата сборки, SWF и абсолютный путь к DSO. */
int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s movie.swf /absolute/path/module.so\n", argv[0]);
        return 2; /* Wrong command / Неверная команда. */
    } /* Call lesson without a remote session / Локальная часть. */
    return lease_button_lesson(argv[1], argv[2], NULL) ? 0 : 1;
}
