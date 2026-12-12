/* Copyright (c) 2026 bhgv
 * EN: Verify the Flash 9 global numeric parsers and predicates.
 * RU: Проверить глобальные функции разбора и проверки чисел Flash 9.
 */
package demo
{
    import flash.display.Sprite;

    public class NumberMovie extends Sprite
    {
        /* EN: Compare direct and first-class numeric calls, including a bad arity.
         * RU: Сверить прямые и сохранённые вызовы, включая неверное число аргументов. */
        public function NumberMovie()
        {
            var integer:Function = parseInt;
            var decimal:Function = parseFloat;
            var nan:Function = isNaN;
            var finite:Function = isFinite;
            trace("integer|" + parseInt("077!") + "|" + integer("077", 8) +
                "|" + parseInt(" \t-0XfF suffix") + "|" + integer("zz!", 36) +
                "|" + integer("42\u000077"));
            trace("decimal|" + parseFloat("\u00A0+.5e1suffix") + "|" + decimal("2e-") +
                "|" + decimal("0x20") + "|" + (1 / decimal("-0") === -Infinity) +
                "|" + decimal("1.25\u00003"));
            trace("check|" + nan(null) + "|" + isNaN(integer(null, 36)) +
                "|" + isNaN(parseInt("3", 1)) + "|" + isNaN(decimal(".")) +
                "|" + finite("42") + "|" + finite(decimal("-Infinity!")) + "|" + isFinite(NaN));
            try
            {
                integer();
            }
            catch (e:ArgumentError)
            {
                trace("arity|" + e.errorID);
            }
        }
    }
}
