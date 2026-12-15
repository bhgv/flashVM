// Copyright (c) 2026 bhgv
// EN: Look up a sibling SWF's definition through a shared application domain.
// RU: Найти определение другого SWF через общий домен приложений.
package demo
{
    import flash.display.Sprite;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;
    import demo.priorExport;

    public class LoaderDomainPeer extends Sprite
    {
        // EN: Check both reflection paths during first-frame construction.
        // RU: Проверить оба способа поиска при построении первого кадра.
        public function LoaderDomainPeer()
        {
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            var sibling:Class = domain.getDefinition("demo.LoaderBytesChild") as Class;
            trace("peer sees sibling", sibling != null, getDefinitionByName("demo::LoaderBytesChild") === sibling,
                domain.getDefinition("demo.LoaderDomainPeer") === LoaderDomainPeer);
            var shared:Function = domain.getDefinition("demo.peerExport") as Function;
            trace("public function", domain.hasDefinition("demo.peerExport"), shared === peerExport,
                getDefinitionByName("demo::peerExport") === shared, shared(6));
            var earlier:Function = demo.priorExport;
            trace("linked package function", demo.priorExport(6), earlier(9),
                earlier === domain.getDefinition("demo.priorExport"));
        }
    }
}
