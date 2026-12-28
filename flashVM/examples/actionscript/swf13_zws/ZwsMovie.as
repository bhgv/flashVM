// Copyright (c) 2026 bhgv
// EN: The identical document is wrapped as FWS, CWS and ZWS.
// RU: Один документ упаковывается как FWS, CWS и ZWS.
package
{
    import flash.display.Sprite;


    public class ZwsMovie extends Sprite
    {
        // EN: Sum the vector and trace the result for each container.
        // RU: Суммировать элементы вектора и вывести результат для каждого контейнера.
        public function ZwsMovie()
        {
            var values:* = new Vector.<int>();
            values.push(4, 7, 11);
            var total:int = 0;
            var i:int = 0;
            for (i = 0; i < values.length; i++)
            {
                total += values[i];
            }
            trace("zws " + total);
        }
    }
}
