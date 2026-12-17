/* Copyright (c) 2026 bhgv
 * EN: Read a prepared AMF3 SOL fixture and preserve its graph across local writeback.
 * RU: Прочитать подготовленный SOL с AMF3 и сохранить его граф между сеансами.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.net.ObjectEncoding;
    import flash.net.SharedObject;
    import flash.net.SharedObjectFlushStatus;
    import flash.utils.ByteArray;

    public class Player9SharedObjectEncodingMovie extends MovieClip
    {


        /* EN: Exercise hosted AMF3 SOL reading, explicit write and automatic save on teardown.
         * RU: Проверить чтение SOL с AMF3, явную запись и автосохранение при завершении. */
        public function Player9SharedObjectEncodingMovie()
        {
            var local:SharedObject = SharedObject.getLocal("player9-amf3");
            trace("default", SharedObject.defaultObjectEncoding, local.objectEncoding);
            var data:Object = local.data;
            var binary:ByteArray = ByteArray(data.bin);
            trace("graph", data.a === data.alias, data.a.peer === data.a, data.a.b === binary,
                data.a.label, binary.readUnsignedByte(), binary.readUnsignedByte(), local.size > 0);
            if (data.phase === undefined)
            {
                write(local);
            }
            else
            {
                trace("writeback", data.phase);
                local.clear();
                trace("cleared", "a" in local.data, local.size);
            }
        }


        /* EN: Observe distinct class and instance encoding settings and retry a refused flush.
         * RU: Проверить свойства кодировки класса и экземпляра и повторить запись после отказа. */
        private function write(local:SharedObject):void
        {
            SharedObject.defaultObjectEncoding = ObjectEncoding.AMF0;
            local.objectEncoding = ObjectEncoding.AMF0;
            trace("AMF0", SharedObject.defaultObjectEncoding, local.objectEncoding);
            local.objectEncoding = ObjectEncoding.AMF3;
            trace("independent", SharedObject.defaultObjectEncoding,
                SharedObject.getLocal("player9-amf3") === local, local.objectEncoding);
            var staticError:int;
            var memberError:int;
            var pathError:int;
            try
            {
                SharedObject.defaultObjectEncoding = 1;
            }
            catch (e:ArgumentError)
            {
                staticError = e.errorID;
            }
            try
            {
                local.objectEncoding = 1;
            }
            catch (e:ArgumentError)
            {
                memberError = e.errorID;
            }
            try
            {
                SharedObject.getLocal("player9-amf3", "");
            }
            catch (e:Error)
            {
                pathError = e.errorID;
            }
            trace("errors", staticError, memberError, pathError, local.objectEncoding);
            local.setProperty("phase", 1);
            var refused:int;
            try
            {
                local.flush(256);
            }
            catch (e:Error)
            {
                refused = e.errorID;
            }
            trace("retry", refused, local.flush(256) === SharedObjectFlushStatus.FLUSHED);
            local.data.phase = 2;
        }
    }
}
