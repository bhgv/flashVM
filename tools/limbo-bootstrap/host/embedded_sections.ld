/* Copyright (c) 2026 bhgv
 * EN: Collect the retained compiler's writable state in one relocatable range.
 * RU: Собрать изменяемое состояние компилятора в перемещаемый диапазон.
 */
SECTIONS
{
    .limbo_state :
    {
        limbo_state_begin = .;
        *(.data .data.* .sdata .sdata.*)
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        limbo_state_end = .;
    }
}
