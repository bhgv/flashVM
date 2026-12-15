// Copyright (c) 2026 bhgv
// EN: Check both playheads when a child seeks inside an explicit removal event.
// RU: Проверить обе позиции при переходе из обработчика явного удаления потомка.
package demo
{
    public class RemovalReentryMovie extends NamedPlacementMovie
    {
        // EN: Enable a second seek in the removal listener for the final transition.
        // RU: Разрешить второй переход из обработчика удаления в последнем переходе.
        override protected function seekDuringRemoval():Boolean
        {
            return true;
        }
    }
}
