/* Copyright (c) 2026 bhgv
 * EN: Check Player 9 domain, host input, menu and live sampler behavior.
 * RU: Проверить домены, системный ввод, меню и живое профилирование Player 9.
 */
package demo
{
    import flash.accessibility.Accessibility;
    import flash.display.MovieClip;
    import flash.events.EventDispatcher;
    import flash.net.URLRequest;
    import flash.net.navigateToURL;
    import flash.sampler.*;
    import flash.system.*;
    import flash.ui.ContextMenu;
    import flash.ui.ContextMenuBuiltInItems;
    import flash.ui.ContextMenuItem;
    import flash.ui.Keyboard;
    import flash.ui.Mouse;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public class Player9HostMovie extends MovieClip
    {
        private var stored:int = 0;

        public function Player9HostMovie()
        {
            namesAndDomains();
            menuAndHost();
            profiling();
        }

        public function hit():void
        {
            ++stored;
        }

        public function get prop():int
        {
            return stored;
        }

        public function set prop(value:int):void
        {
            stored = value;
        }

        private function namesAndDomains():void
        {
            var ns:Namespace = new Namespace("test", "urn:flashvm");
            var implicit:Namespace = new Namespace("urn:other");
            var name:QName = new QName(ns, "entry");
            var wildcard:QName = new QName(null, "*");
            trace("namespace|" + ns.prefix + "|" + ns.uri + "|" + (implicit.prefix === undefined));
            trace("qname|" + name.uri + "|" + name.localName + "|" + name.toString() + "|" + wildcard.toString());
            var as3:Namespace = getDefinitionByName("AS3") as Namespace;
            var proxy:Namespace = getDefinitionByName("flash.utils::flash_proxy") as Namespace;
            trace("global-names|" + (as3.uri === "http://adobe.com/AS3/2006/builtin") + "|" +
                (proxy.uri === "http://www.adobe.com/2006/actionscript/flash/proxy"));

            var active:ApplicationDomain = ApplicationDomain.currentDomain;
            var child:ApplicationDomain = new ApplicationDomain(active);
            var isolated:ApplicationDomain = new ApplicationDomain();
            trace("domain|" + (ApplicationDomain.currentDomain === active) + "|" + (child.parentDomain === active) +
                "|" + child.hasDefinition("demo.Player9HostMovie") + "|" +
                (child.getDefinition("demo::Player9HostMovie") === Player9HostMovie) + "|" +
                isolated.hasDefinition("demo.Player9HostMovie"));
            var absent:Boolean = false;
            try
            {
                child.getDefinition("demo::MissingClass");
            }
            catch (e:ReferenceError)
            {
                absent = e.errorID === 1065;
            }
            trace("domain-miss|" + absent + "|" + isolated.hasDefinition("flash.display::Sprite"));
            var hostDomain:SecurityDomain = SecurityDomain.currentDomain;
            var settings:LoaderContext = new LoaderContext(false, child, hostDomain);
            settings.checkPolicyFile = true;
            trace("loader-context|" + settings.checkPolicyFile + "|" + (settings.applicationDomain === child) + "|" +
                (settings.securityDomain === SecurityDomain.currentDomain));
        }

        private function menuAndHost():void
        {
            var menu:ContextMenu = new ContextMenu();
            menu.customItems.push(new ContextMenuItem("Open"));
            contextMenu = menu;
            var copy:ContextMenu = menu.clone();
            copy.hideBuiltInItems();
            copy.customItems[0].caption = "Copy";
            trace("context-menu|" + (contextMenu === menu) + "|" + (menu is EventDispatcher) + "|" +
                menu.builtInItems.print + "|" + copy.builtInItems.print + "|" + menu.customItems[0].caption + "|" + copy.customItems[0].caption);
            var builtIn:ContextMenuBuiltInItems = menu.builtInItems.clone();
            var items:Array = [new ContextMenuItem("New")];
            copy.builtInItems = builtIn;
            copy.customItems = items;
            trace("context-menu replace", copy.builtInItems === builtIn, copy.customItems === items,
                menu.customItems[0].caption);
            Mouse.hide();
            Mouse.show();
            trace("keyboard|" + Keyboard.ENTER + "|" + Keyboard.LEFT + "|" + Keyboard.F15 + "|" +
                Keyboard.isAccessible() + "|" + Keyboard.capsLock + "|" + Keyboard.numLock);
            var old:Boolean = System.useCodePage;
            System.useCodePage = !old;
            trace("system|" + (System.useCodePage !== old) + "|" + (System.totalMemory > 0) + "|" + (System.vmVersion.length > 0));
            System.useCodePage = old;
            trace("capabilities|" + Capabilities.isDebugger + "|" + Capabilities.playerType + "|" +
                (Capabilities.version.length > 0) + "|" + Accessibility.active);
            try
            {
                Accessibility.updateProperties();
            }
            catch (accessUpdate:Error)
            {
                trace("accessibility update", accessUpdate.errorID);
            }
            try
            {
                Accessibility.sendEvent(this, 0, 0);
            }
            catch (accessSend:Error)
            {
                trace("accessibility send", accessSend.errorID);
            }
            fscommand("flashvm-library-test", "example");
            var navigate:Function = getDefinitionByName("flash.net::navigateToURL") as Function;
            navigate(new URLRequest("sample.swf"), "_self");
            trace("host-functions|true");
        }

        private function profiling():void
        {
            var saved:Function = hit;
            var name:QName = new QName("prop");
            var named:Boolean = false;
            for each (var member:QName in getMemberNames(this))
            {
                if (member.localName === "prop" && member.uri === "")
                {
                    named = true;
                }
            }

            clearSamples();
            startSampling();
            var value:Object = {z: 7};
            saved();
            prop = 12;
            var read:int = prop;
            pauseSampling();

            var id:Number = 0;
            var retained:NewObjectSample;
            var calls:Boolean = false;
            var frames:Boolean = false;
            var live:Boolean = false;
            for each (var sample:Sample in getSamples())
            {
                if (sample is NewObjectSample)
                {
                    var allocated:NewObjectSample = NewObjectSample(sample);
                    if (allocated.object === value)
                    {
                        retained = allocated;
                        id = allocated.id;
                        live = allocated.type === Object && allocated.time >= 0;
                    }
                }
                else if (sample.stack && sample.stack.length)
                {
                    var stackEntry:StackFrame = sample.stack[0] as StackFrame;
                    calls = calls || (stackEntry !== null && stackEntry.toString().length > 2);
                    frames = frames || (stackEntry !== null && stackEntry.name.length > 0 &&
                        stackEntry.file === null && stackEntry.line === 0);
                }
            }
            var counter:Function = getDefinitionByName("flash.sampler::_getInvocationCount") as Function;
            trace("sampling|" + live + "|" + calls + "|" + (id > 0) + "|" + (getSampleCount() > 0) +
                "|" + (getSize(value) > 0));
            trace("sampler frames", frames);
            trace("profiles|" + named + "|" + getInvocationCount(saved, null) + "|" + isGetterSetter(this, name) +
                "|" + getGetterInvocationCount(this, name) + "|" + getSetterInvocationCount(this, name) + "|" + counter(this, name, 1));
            value = null;
            startSampling();
            System.gc();
            pauseSampling();
            var collected:Boolean = false;
            for each (var released:Sample in getSamples())
            {
                if (released is DeleteObjectSample && DeleteObjectSample(released).id === id)
                {
                    collected = DeleteObjectSample(released).size > 0 && getQualifiedSuperclassName(released) === "flash.sampler::Sample";
                }
            }
            trace("sampler-release|" + (collected && retained !== null && retained.object === null));
            clearSamples();
            trace("sampler-clear|" + getSampleCount());
            stopSampling();
        }
    }
}
