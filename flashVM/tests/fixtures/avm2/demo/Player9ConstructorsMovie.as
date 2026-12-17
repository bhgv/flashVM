/* Copyright (c) 2026 bhgv
 * EN: Check native Player 9 construction and rejection by exact class and error ID.
 * RU: Сверить конструкторы Player 9 и отказы по точному классу и номеру ошибки.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.TextEvent;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public final class Player9ConstructorsMovie extends Sprite
    {
        public function Player9ConstructorsMovie()
        {
            var names:Array = [
                "flash.system::Security", "flash.system::IME",
                "flash.text::Font", "flash.system::System",
                "flash.external::ExternalInterface", "flash.text::TextSnapshot",
                "flash.accessibility::Accessibility", "Class",
                "flash.system::Capabilities", "Math",
                "adobe.utils::CustomActions", "adobe.utils::XMLUI",
                "flash.events::EventPhase", "flash.events::TextEvent",
                "flash.filters::BitmapFilter", "flash.filters::BitmapFilterQuality",
                "flash.filters::BitmapFilterType", "flash.filters::DisplacementMapFilterMode",
                "flash.printing::PrintJobOrientation", "flash.sampler::DeleteObjectSample",
                "flash.sampler::NewObjectSample", "flash.sampler::Sample",
                "flash.sampler::StackFrame", "flash.system::IMEConversionMode",
                "flash.system::SecurityDomain", "flash.system::SecurityPanel",
                "flash.text::AntiAliasType", "flash.text::FontStyle",
                "flash.text::FontType", "flash.text::GridFitType",
                "flash.text::StaticText", "flash.text::TextColorType",
                "flash.text::TextDisplayMode", "flash.text::TextFieldAutoSize",
                "flash.text::TextFieldType", "flash.text::TextFormatAlign",
                "flash.text::TextFormatDisplay", "flash.text::TextRenderer",
                "flash.trace::Trace", "flash.ui::KeyLocation",
                "flash.ui::Keyboard", "flash.ui::Mouse",
                "flash.utils::Endian", "flash.utils::Proxy",
                "flash.xml::XMLNodeType"
            ];
            for each (var name:String in names)
            {
                var kind:Class = getDefinitionByName(name) as Class;
                try
                {
                    var value:Object = new kind();
                    trace("construct", name, getQualifiedClassName(value), getQualifiedSuperclassName(value));
                }
                catch (error:Error)
                {
                    trace("construct", name, error.name, error.errorID);
                }
            }
            var event:TextEvent = new TextEvent("input", true, true, "sample");
            trace("text event", event.type, event.bubbles, event.cancelable, event.text);
            functions();
        }

        private function functions():void
        {
            var ctor:Class = getDefinitionByName("Function") as Class;
            var kind:Class = getDefinitionByName("Class") as Class;
            var empty:Function = new ctor();
            var initial:Object = empty.prototype;
            trace("empty function", empty() === undefined, empty.length, initial.constructor === empty,
                getQualifiedClassName(empty));
            empty.prototype = {id: 5};
            trace("function instance", (new empty()).id, empty.prototype !== initial);
            trace("class prototype", kind["prototype"].constructor === kind);
            try
            {
                new ctor("return 3");
            }
            catch (error:EvalError)
            {
                trace("function source", error.errorID);
            }
        }
    }
}
