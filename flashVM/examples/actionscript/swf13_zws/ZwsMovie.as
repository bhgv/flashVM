// Copyright (c) 2026 bhgv
// EN: The identical document is wrapped as FWS, CWS and ZWS.
// RU: Один документ упаковывается как FWS, CWS и ZWS.
package {
    import flash.display.Sprite;
    public class ZwsMovie extends Sprite {
        public function ZwsMovie() {
            var values:Vector.<int> = new Vector.<int>();
            values.push(4, 7, 11);
            var total:int = 0;
            for (var i:int = 0; i < values.length; i++) {
                total += values[i];
            }
            trace("zws", total);
        }
    }
}
