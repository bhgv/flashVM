/* Copyright (c) 2026 bhgv
 * EN: Call an authored class to check reference coercion and typed failures.
 * RU: Вызвать авторский класс и проверить приведение ссылки и типы ошибок.
 */
package demo
{
    import flash.display.MovieClip;

    public class ClassCastMovie extends MovieClip
    {

        // EN: Exercise both a linked class property and a class stored in a dynamic value.
        // RU: Проверить связанное имя класса и класс, сохранённый в динамическом значении.
        public function ClassCastMovie()
        {
            var value:* = this;
            var target:* = ClassCastMovie;
            trace("root", name);
            trace("direct", ClassCastMovie(value) === this);
            trace("dynamic", target(value) === this);
            trace("undefined", ClassCastMovie(undefined) === null);
            trace("null", target(null) === null);
            try
            {
                target({});
            }
            catch (wrong:TypeError)
            {
                trace("type", wrong.errorID);
            }
            try
            {
                target(this, this);
            }
            catch (wrong:ArgumentError)
            {
                trace("arity", wrong.errorID);
            }
        }
    }
}
