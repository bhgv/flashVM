// Copyright (c) 2026 bhgv
// EN: Supply the scene data from a separately linked AS3 source.
// RU: Задать данные сцены в отдельно компилируемом исходнике AS3.
package demo
{
    internal class FilterCatalog
    {
        public static function items():XMLList
        {
            var menu:XML = <menu>
                <item id="a"><price>2</price></item>
                <item id="b"><price>5</price></item>
                <item id="c"><price>1</price></item>
                <item id="d"><price>9</price></item>
            </menu>;
            return menu.item;
        }
    }
}
