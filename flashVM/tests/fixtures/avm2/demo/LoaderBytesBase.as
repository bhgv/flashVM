// Copyright (c) 2026 bhgv
// EN: Export an inherited instance method from the first loaded SWF.
// RU: Экспортировать унаследованный метод экземпляра из первого загруженного SWF.
package demo
{
    import flash.display.Sprite;

    public class LoaderBytesBase extends Sprite
    {
        // EN: Return a marker for cross-SWF instance method resolution.
        // RU: Вернуть маркер для проверки поиска метода экземпляра между SWF.
        public function inheritedValue():int
        {
            return 12;
        }
    }
}
