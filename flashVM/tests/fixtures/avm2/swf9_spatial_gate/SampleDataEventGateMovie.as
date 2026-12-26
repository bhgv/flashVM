// Copyright (c) 2026 bhgv
// EN: A SWF 9 caller must not see the SWF 10 SampleDataEvent definition.
// RU: Вызывающий код SWF 9 не должен видеть определение SampleDataEvent из SWF 10.
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;


    // EN: A document without static references to SWF 10 classes.
    // RU: Документ без статических ссылок на классы SWF 10.
    public final class SampleDataEventGateMovie extends MovieClip
    {
        // EN: Check both domain and global reflection, then the expected error.
        // RU: Проверить рефлексию домена и глобальную рефлексию, затем ожидаемую ошибку.
        public function SampleDataEventGateMovie()
        {
            super();
            trace("sample gate", ApplicationDomain.currentDomain.hasDefinition("flash.events.SampleDataEvent"));
            try
            {
                getDefinitionByName("flash.events::SampleDataEvent");
            }
            catch (error:ReferenceError)
            {
                trace("rejected", error.errorID);
            }
        }
    }
}
