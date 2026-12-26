// Copyright (c) 2026 bhgv
// EN: Verify that the SWF 9 FileReference lacks the SWF 10 members.
// RU: Проверить отсутствие новых членов FileReference у вызывающего SWF 9.
package
{
    import flash.display.MovieClip;
    import flash.net.FileReference;


    // EN: Use late binding to avoid static references to the new traits.
    // RU: Использовать позднее связывание без статических ссылок на новые свойства.
    public final class FileReferenceLoadGateMovie extends MovieClip
    {
        // EN: Observe a missing member, not the SWF 10 operation-order exception.
        // RU: Наблюдать отсутствующий член, а не ошибку порядка вызовов SWF 10.
        public function FileReferenceLoadGateMovie()
        {
            super();
            var file:Object = new FileReference();
            var missingLoad:Boolean = false;
            var missingData:Boolean = false;
            try
            {
                missingLoad = file["load"] === undefined;
            }
            catch (error:ReferenceError)
            {
                missingLoad = true;
            }
            try
            {
                missingData = file["data"] === undefined;
            }
            catch (error:ReferenceError)
            {
                missingData = true;
            }
            trace("swf9 file gate", missingLoad, missingData);
        }
    }
}
