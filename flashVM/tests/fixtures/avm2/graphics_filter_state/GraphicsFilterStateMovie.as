/* Copyright (c) 2026 bhgv
 * EN: SWF9 display filter snapshots and explicit/implicit cache preference.
 * RU: Снимки фильтров SWF9 и явное/неявное предпочтение кэша.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.filters.ColorMatrixFilter;
    import flash.filters.BlurFilter;

    public class GraphicsFilterStateMovie extends MovieClip
    {
        public function GraphicsFilterStateMovie()
        {
            super();
            var card:Shape = new Shape();
            addChild(card);
            var blur:BlurFilter = new BlurFilter(2, 3, 1);
            var filter:ColorMatrixFilter = new ColorMatrixFilter([
                0,1,0,0,0, 1,0,0,0,0, 0,0,1,0,0, 0,0,0,1,0
            ]);
            var list:Array = [filter,blur];
            card.filters = list;
            list.pop();
            blur.blurX = 12;
            var detached:Array = card.filters;
            trace("snapshot " + (card.cacheAsBitmap && detached.length == 2 &&
                detached[0] !== filter && detached[1].blurX == 2));
            detached.pop();
            trace("detach " + (card.filters.length == 2));
            card.filters = [];
            trace("clear " + (!card.cacheAsBitmap && card.filters.length == 0));
            card.cacheAsBitmap = true;
            card.filters = [filter];
            card.filters = null;
            trace("preference " + (card.cacheAsBitmap && card.filters.length == 0));
            card.cacheAsBitmap = false;
            trace("reset " + !card.cacheAsBitmap);
        }
    }
}
