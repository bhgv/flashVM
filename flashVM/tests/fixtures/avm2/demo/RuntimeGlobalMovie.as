// Copyright (c) 2026 bhgv
// Exercise computed package names across ABC blocks. / Проверить вычисляемые имена пакета между блоками ABC.
package demo {
    import flash.display.MovieClip;
    import runtime_global_values.value;
    import runtime_global_values.constant;
    import runtime_global_values.step;
    public class RuntimeGlobalMovie extends MovieClip {
        // EN: Create the runtime qualifier. / RU: Создать квалификатор при выполнении.
        public function RuntimeGlobalMovie() {
            run(new Namespace("runtime_global_values"), "value", "step", "constant");
        }

        // EN: Exercise exported definitions and error codes. / RU: Проверить экспорт и коды ошибок.
        private function run(space:Namespace, name:String, method:String, key:String):void {
            trace(space::[name]);
            space::[name] = 45;
            trace(value, space::[method](2), space::[key]);
            try {
                space::[key] = 8;
            } catch (e:ReferenceError) {
                trace(e.errorID, constant);
            }
            try {
                trace(space::["absent"]);
            } catch (e:ReferenceError) {
                trace(e.errorID);
            }
            var included:Function = step;
        }
    }
}
