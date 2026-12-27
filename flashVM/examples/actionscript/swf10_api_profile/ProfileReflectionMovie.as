// Copyright (c) 2026 bhgv
// EN: Inspect native names without static references to later classes.
// RU: Проверить нативные имена без статических ссылок на поздние классы.
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;


    public final class ProfileReflectionMovie extends MovieClip
    {
        public function ProfileReflectionMovie()
        {
            super();
            stop();

            // EN: A string lookup should consult the calling plan's catalogue.
            // RU: Поиск по строке должен учитывать каталог вызывающего плана.
            trace("sample", ApplicationDomain.currentDomain.hasDefinition("flash.events.SampleDataEvent"));
            trace("vector3d", ApplicationDomain.currentDomain.hasDefinition("flash.geom.Vector3D"));
            var found:Boolean = false;
            try
            {
                found = getDefinitionByName("flash.events::SampleDataEvent") != null;
            }
            catch (error:ReferenceError)
            {
                found = false;
            }
            trace("lookup", found);
            trace("old", ApplicationDomain.currentDomain.hasDefinition("flash.events.Event"));
            trace("touch", ApplicationDomain.currentDomain.hasDefinition("flash.events.TouchEvent"));
            trace("multitouch", ApplicationDomain.currentDomain.hasDefinition("flash.ui.Multitouch"),
                ApplicationDomain.currentDomain.hasDefinition("flash.ui.MultitouchInputMode"));
            trace("gestures", ApplicationDomain.currentDomain.hasDefinition("flash.events.GestureEvent"),
                ApplicationDomain.currentDomain.hasDefinition("flash.events.GesturePhase"),
                ApplicationDomain.currentDomain.hasDefinition("flash.events.TransformGestureEvent"),
                ApplicationDomain.currentDomain.hasDefinition("flash.events.PressAndTapGestureEvent"));
        }
    }
}
