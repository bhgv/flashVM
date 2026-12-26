// Copyright (c) 2026 bhgv
// EN: SWF 9 callers cannot access the SWF 10 save member.
// RU: Вызывающий SWF 9 не может обращаться к члену save из SWF 10.
package
{
    import flash.display.MovieClip;
    import flash.net.FileReference;
    public final class FileReferenceSaveGateMovie extends MovieClip
    {


        // EN: Late binding verifies both membership and call admission.
        // RU: Позднее связывание проверяет наличие члена и допуск вызова.
        public function FileReferenceSaveGateMovie()
        {
            super();
            var file:Object = new FileReference();
            trace("save member", "save" in file, file.hasOwnProperty("save"));
            try
            {
                file["save"]("not sent");
            }
            catch (error:ReferenceError)
            {
                trace("save gate", error.errorID);
            }
        }
    }
}
