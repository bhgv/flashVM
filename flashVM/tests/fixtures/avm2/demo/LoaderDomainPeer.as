// Copyright (c) 2026 bhgv
// EN: Look up a sibling SWF's definition through a shared application domain.
// RU: Найти определение другого SWF через общий домен приложений.
package demo
{
    import flash.display.Sprite;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;
    import demo.priorExport;
    import demo.priorCount;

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
            var before:int = demo.priorCount;
            demo.priorCount = before + 38;
            trace("linked package slot", before, demo.priorCount,
                domain.getDefinition("demo.priorCount"), earlier(6));
            checkClass(sibling);
        }

        // EN: Exercise lexical class identity, both kinds of type operands and the typed method.
        // RU: Проверить идентичность класса, оба вида типизации и сигнатуру метода.
        private function checkClass(reflected:Class):void
        {
            var token:Class = LoaderBytesChild;
            var instance:* = new LoaderBytesChild();
            var checked:Function = identity;
            trace("linked package class", token === reflected, instance instanceof reflected,
                instance is LoaderBytesChild, (instance as LoaderBytesChild) === instance,
                instance is token, (instance as token) === instance, new Sprite() is token);
            trace("linked package signature", checked(instance) === instance, checked() === null);
            try
            {
                checked(new Sprite());
                trace("wrong type accepted");
            }
            catch (error:TypeError)
            {
                trace("linked package type error", error.errorID);
            }
        }

        // EN: Require an instance of the first SWF's class or null on entry and return.
        // RU: Требовать экземпляр класса первого SWF либо null на входе и выходе.
        private function identity(value:LoaderBytesChild = null):LoaderBytesChild
        {
            return value;
        }
    }
}
