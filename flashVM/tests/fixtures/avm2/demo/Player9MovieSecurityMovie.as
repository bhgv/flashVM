/* Copyright (c) 2026 bhgv
 * EN: Check both directions of native cross-movie grants and persistent settings scopes.
 * RU: Проверить оба направления доступа между фильмами и области постоянного хранения.
 */
package demo
{
    import flash.display.Loader;
    import flash.display.LoaderInfo;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.net.SharedObject;
    import flash.net.URLRequest;
    import flash.system.Capabilities;
    import flash.system.IME;
    import flash.system.Security;
    import flash.system.System;
    import flash.text.TextField;
    import flash.utils.getQualifiedClassName;

    public final class Player9MovieSecurityMovie extends Sprite
    {
        private var peer:Loader;
        private var markup:TextField;

        /* EN: Select the child, caller or persistent settings fixture by origin parameters.
         * RU: Выбрать фильм-потомок, вызывающий фильм или проверку хранилища по параметрам источника. */
        public function Player9MovieSecurityMovie()
        {
            var parameters:Object = loaderInfo.parameters;
            if (parameters.role == "child")
            {
                if (parameters.grant == "normal")
                {
                    Security.allowDomain(loaderInfo.loaderURL);
                }
                else if (parameters.grant == "insecure")
                {
                    Security.allowInsecureDomain("unrelated.test", loaderInfo.loaderURL);
                }
                trace("child", loaderInfo.childAllowsParent, loaderInfo.parentAllowsChild);
            }
            else if (parameters.role == "storage")
            {
                storage(parameters);
            }
            else if (parameters.role == "html")
            {
                images();
            }
            else if (parameters.role == "inline")
            {
                trace("inline first frame");
            }
            else
            {
                peer = new Loader();
                addChild(peer);
                peer.contentLoaderInfo.addEventListener(Event.INIT, loaded);
                peer.load(new URLRequest("peer.swf"));
            }
        }


        /* EN: Resolve one authored image and one image backed by the named VFS loader.
         * RU: Разрешить авторское изображение и изображение из именованного загрузчика VFS. */
        private function images():void
        {
            var sample:TextField = new TextField();
            sample.htmlText = "A<img src='one.jpg'>B<img id='empty' src=''>C<img id='no-source'>D";
            trace("image positions", "[" + sample.text + "]", sample.getTextFormat(1, 2).size);
            sample.condenseWhite = true;
            sample.htmlText = "A   <img src='one.jpg'>   B";
            trace("condensed image", "[" + sample.text + "]");
            markup = new TextField();
            addChild(markup);
            markup.htmlText = '<IMG src="peer.swf" ID="a&amp;b"/>' +
                '<img id="local" src="demo.Player9HTMLIcon"/>' +
                '<img id="a&amp;b" src="missing.swf"/>plain';
            trace("named image positions", "[" + markup.text + "]");
            var embedded:Object = markup.getImageReference("local");
            trace("embedded", embedded is Player9HTMLIcon, embedded === markup.getImageReference("local"));
            var image:Loader = markup.getImageReference("a&b") as Loader;
            trace("external", image != null, image === markup.getImageReference("a&b"));
            trace("missing", markup.getImageReference("A&b"), markup.getImageReference(null));
            if (image)
            {
                image.contentLoaderInfo.addEventListener(Event.COMPLETE, imageLoaded);
            }
        }


        /* EN: Observe the loaded content, then replace HTML with identical plain bytes.
         * RU: Проверить загруженное содержимое, затем заменить HTML теми же байтами текста. */
        private function imageLoaded(event:Event):void
        {
            var image:Loader = markup.getImageReference("a&b") as Loader;
            trace("external completed", image != null && image.content != null);
            markup.text = markup.text;
            trace("image removed", markup.getImageReference("a&b"), markup.getImageReference("local"));
        }

        /* EN: Exercise both raw getters and getChildAt before granting access to our own domain.
         * RU: Проверить аксессоры и getChildAt перед разрешением доступа к нашему домену. */
        private function loaded(event:Event):void
        {
            var info:LoaderInfo = peer.contentLoaderInfo;
            try
            {
                trace("content", info.content != null);
            }
            catch (blocked:SecurityError)
            {
                trace("blocked", blocked.errorID);
            }
            try
            {
                trace("child index", peer.getChildAt(0) != null);
            }
            catch (indexed:SecurityError)
            {
                trace("child index", indexed.name);
            }
            try
            {
                trace("application domain", info.applicationDomain != null);
            }
            catch (missing:SecurityError)
            {
                trace("application domain blocked", missing.errorID);
            }
            trace("relation before", info.sameDomain, info.childAllowsParent, info.parentAllowsChild);
            Security.allowDomain(info.url);
            trace("relation after", info.sameDomain, info.childAllowsParent, info.parentAllowsChild);
        }

        /* EN: Verify the selected storage namespace and a later attempted policy change.
         * RU: Проверить выбранную область хранения и последующую попытку смены политики. */
        private function storage(parameters:Object):void
        {
            var capabilities:Object = Capabilities;
            trace("capabilities word", capabilities["_internal"]);
            var input:IME = System.ime;
            trace("IME", getQualifiedClassName(input), input === System.ime, Capabilities.hasIME);
            input.addEventListener("imeComposition", composition);
            input.dispatchEvent(new Event("imeComposition"));
            input.removeEventListener("imeComposition", composition);
            trace("IME handler removed", !input.hasEventListener("imeComposition"));
            trace("exact default", Security.exactSettings);
            Security.exactSettings = parameters.legacy != "1";
            trace("exact chosen", Security.exactSettings);
            var slot:SharedObject = SharedObject.getLocal("policy", "/");
            trace("stored", slot.data.value);
            if (parameters.write == "7")
            {
                slot.data.value = 7;
                trace("flush", slot.flush());
            }
            try
            {
                Security.exactSettings = !Security.exactSettings;
                trace("unlocked", Security.exactSettings);
            }
            catch (locked:SecurityError)
            {
                trace("settings locked", Security.exactSettings);
            }
        }


        /* EN: Confirm inherited event dispatch delivers through the IME singleton.
         * RU: Убедиться, что унаследованная доставка событий работает через объект IME. */
        private function composition(event:Event):void
        {
            trace("IME event", event.currentTarget === System.ime);
        }
    }
}
