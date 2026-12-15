/* Copyright (c) 2026 bhgv
 * EN: Observe initialization of a SWF loaded from its bytes.
 * RU: Проверить инициализацию SWF, загруженного из массива байтов.
 */
package demo
{
    import flash.display.Sprite;
    import flash.system.ApplicationDomain;

    public class LoaderBytesChild extends Sprite
    {
        public var product:int = priorExport(3); // Retain the package export. / Сохранить экспорт пакета.

        // EN: Capture the scope used when the first frame constructs the child.
        // RU: Запомнить область, в которой первый кадр создаёт потомка.
        public function LoaderBytesChild()
        {
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            if (domain.hasDefinition("demo.LoaderDomainMovie"))
            {
                trace("constructor domain", domain.getDefinition("demo.LoaderBytesChild") === LoaderBytesChild);
            }
            trace("child");
        }
    }
}
