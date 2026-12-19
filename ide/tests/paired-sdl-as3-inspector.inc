/* Copyright (c) 2026 bhgv
 * EN: Route an inspector check through either the XML rail or its keyboard command.
 * RU: Выполнить проверку инспектора через полку XML либо соответствующую клавишу.
 */


/* EN: Click the zero-based row of the current debugger column or send the original key chord.
 * RU: Нажать строку текущей колонки отладчика с номером от нуля или отправить исходное сочетание клавиш. */
static void inspector_action(int row, SDL_Keycode code, SDL_Scancode scan, Uint16 modifiers)
{
    if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
    {
        click(880, 61 + row * 32);
    }
    else
    {
        chord(code, scan, modifiers);
    }
}
