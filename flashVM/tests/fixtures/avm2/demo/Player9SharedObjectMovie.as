/* Copyright (c) 2026 bhgv
 * EN: Exercise local SharedObject persistence across different playback contexts.
 * RU: Проверить локальный SharedObject между разными сеансами воспроизведения.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.net.SharedObject;
    import flash.net.SharedObjectFlushStatus;

    public class Player9SharedObjectMovie extends MovieClip
    {
        /* EN/RU: Open the same record in the writer and reader contexts. / Открыть запись в двух сеансах. */
        public function Player9SharedObjectMovie()
        {
            var local:SharedObject = SharedObject.getLocal("player9-storage");
            trace("same", local === SharedObject.getLocal("player9-storage"), local.data is Object);
            if (local.data.nested === undefined)
            {
                write(local);
            }
            else
            {
                trace("restored", local.data.nested.label, local.data.nested.count, local.data.nested[3],
                    local.data["ключ"], local.data.alias === local.data.nested,
                    "omitted" in local.data, "nullValue" in local.data, local.size > 0);
                local.clear();
                trace("cleared", "nested" in local.data, local.size);
            }
        }

        /* EN/RU: Persist a graph and leave a nested change for session-end writeback. / Сохранить граф и изменить вложение. */
        private function write(local:SharedObject):void
        {
            var nested:Object = {label:"saved", count:1};
            nested[3] = 9;
            local.setProperty("nested", nested);
            local.setProperty("alias", nested);
            local.setProperty("ключ", 7);
            local.setProperty("omitted", 0);
            local.setProperty("nullValue", false);
            trace("inserted", local.data.nested === nested, local.data["ключ"], local.data.omitted,
                local.data.nullValue);
            local.setProperty("omitted");
            local.setProperty("nullValue", null);
            trace("deleted", "omitted" in local.data, "nullValue" in local.data, local.size > 0);
            var error:int;
            try
            {
                local.flush(256);
            }
            catch (e:Error)
            {
                error = e.errorID;
            }
            trace("retry", error, local.flush(256) === SharedObjectFlushStatus.FLUSHED);
            nested.count = 2;
        }
    }
}
