/* Copyright (c) 2026 bhgv
 * EN: Verify that the lib9 controls affect the C runtime's floating-point environment.
 * RU: Проверить действие настроек lib9 на окружение плавающей точки библиотеки C.
 */
#include "lib9.h"
#include <fenv.h>
#include <stdio.h>


/* EN: Check hardware rounding in both directions and test selective replacement of status flags.
 * RU: Проверить аппаратное округление в обе стороны и выборочную замену флагов состояния. */
static int check_environment(void)
{
    const ulong lib9_modes[] = {FPRNR, FPRNINF, FPRPINF, FPRZ};
    const int libc_modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    const size_t modes = sizeof(libc_modes) / sizeof(*libc_modes);
    const ulong precision = getfcr() & FPPMASK;
    for (size_t i = 0; i < modes; ++i)
    {
        setfcr(precision | lib9_modes[i]);
        if (fegetround() != libc_modes[i])
        {
            fprintf(stderr, "lib9 rounding mode %lu did not reach libc\n", lib9_modes[i]);
            return 0;
        }
        const size_t next = (i + 1) % modes;
        if (fesetround(libc_modes[next]) || (getfcr() & (FPRMASK | FPPMASK)) != (precision | lib9_modes[next]))
        {
            fprintf(stderr, "lib9 did not read back the libc rounding change\n");
            return 0;
        }
    }
    setfcr(precision | FPRNINF);
    setfsr(FPAZDIV | FPAINVAL);
    if (getfsr() != (FPAZDIV | FPAINVAL) ||
        (fetestexcept(FE_ALL_EXCEPT) & (FE_DIVBYZERO | FE_INVALID)) != (FE_DIVBYZERO | FE_INVALID))
    {
        fprintf(stderr, "lib9 did not expose the requested floating-point status\n");
        return 0;
    }
    setfsr(0);
    if (getfsr() || fetestexcept(FE_ALL_EXCEPT) || fegetround() != FE_DOWNWARD)
    {
        fprintf(stderr, "lib9 did not clear the status independently\n");
        return 0;
    }
    setfcr(precision | FPRZ);
    if (getfsr() || fetestexcept(FE_ALL_EXCEPT) || fegetround() != FE_TOWARDZERO)
    {
        fprintf(stderr, "lib9 did not change rounding independently\n");
        return 0;
    }
    return 1;
}


/* EN: Save and restore the caller's floating-point environment around the checks.
 * RU: Сохранить и восстановить состояние плавающей точки вокруг проверок. */
int main(void)
{
    fenv_t original;
    if (fegetenv(&original))
    {
        fprintf(stderr, "Cannot save the floating-point environment\n");
        return EXIT_FAILURE;
    }
    const int passed = check_environment();
    if (fesetenv(&original) || !passed)
    {
        return EXIT_FAILURE;
    }
    puts("lib9 and libc agree on rounding and status flags");
    return EXIT_SUCCESS;
}
