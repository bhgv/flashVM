// Copyright (c) 2026 bhgv
// EN: Serialize a primitive and a graph through the two external AMF3 views.
// RU: Сериализовать число и граф через два потока IExternalizable.
package demo
{
    import flash.utils.Endian;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;
    import flash.utils.IExternalizable;
    import flash.utils.getQualifiedClassName;

    public class MediaAMFRecord implements IExternalizable
    {
        public var code:int;
        public var payload:Array;
        public var viewName:String;
        public var input:IDataInput;

        public function writeExternal(output:IDataOutput):void
        {
            viewName = getQualifiedClassName(output);
            output.endian = Endian.LITTLE_ENDIAN;
            output.writeShort(code);
            output.writeMultiByte("Я", "windows-1251");
            output.writeObject(payload);
        }

        public function readExternal(source:IDataInput):void
        {
            viewName = getQualifiedClassName(source);
            input = source;
            source.endian = Endian.LITTLE_ENDIAN;
            code = source.readShort();
            if (source.readMultiByte(1, "cp1251") != "Я")
            {
                throw new Error("AMF external charset");
            }
            payload = source.readObject() as Array;
        }
    }
}
