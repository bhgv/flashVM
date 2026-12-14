// Copyright (c) 2026 bhgv
// EN: Emit explicit fields and an object reference through IDynamicPropertyOutput.
// RU: Записать выбранные поля и ссылку на объект через IDynamicPropertyOutput.
package demo
{
    import flash.net.IDynamicPropertyOutput;
    import flash.net.IDynamicPropertyWriter;

    public class MediaAMFWriter implements IDynamicPropertyWriter
    {
        public var output:IDynamicPropertyOutput;

        public function writeDynamicProperties(value:Object, target:IDynamicPropertyOutput):void
        {
            output = target;
            target.writeDynamicProperty("answer", 42);
            target.writeDynamicProperty("self", value);
        }
    }
}
