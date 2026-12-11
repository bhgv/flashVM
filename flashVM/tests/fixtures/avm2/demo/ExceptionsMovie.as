/* Copyright (c) 2026 bhgv
 * EN: Drive nested AVM2 exception dispatch, cleanup and native Error from a document class.
 * RU: Проверить вложенный перехват, очистку и нативный Error из класса документа AVM2.
 */
package demo {
    import flash.display.MovieClip;

    public class ExceptionsMovie extends MovieClip {
        private var order:String = ""; // EN/RU: Effect order / порядок эффектов.

        // EN: Exercise both handled and escaping paths through the same methods.
        // RU: Проверить обработанные и выходящие наружу пути одних методов.
        public function ExceptionsMovie() {
            trace("nested", nested(new ScaledMeter()), nested("first"), nested(9), order);
            trace("switch", dispatch(-1), dispatch(0), dispatch(1), dispatch(2), dispatch(3), dispatch(4), dispatch(99));
            trace("cleanup", replacedReturn(false), replacedReturn(true), nullHandled(), loopCleanup());
            try {
                raise(new Error("broken", 41));
            } catch (problem:Error) {
                trace("error", problem.name, problem.message, problem.errorID, problem.toString());
            }
            var made:* = Error("");
            var named:Error = made as Error;
            named.name = "Empty";
            trace("empty error", made is Error, ({} as Error) === null, named.toString(), named.errorID);
            try {
                trace("native exception");
            } catch (problem:Error) {
                var details:* = problem["context"];
                trace("native", problem.name, problem.message, problem.errorID, problem["code"], details.operation);
            }
            trace("before escape");
            try {
                trace("escape pending");
                raise("escape");
            } finally {
                trace("escape cleanup");
            }
        }

        // EN: Raise the value from a nested call so the caller can catch it.
        // RU: Бросить значение во вложенном вызове для перехвата вызывающим методом.
        private function raise(value:*):void {
            throw value;
        }

        // EN: Preserve the chosen result or rethrow through nested cleanup.
        // RU: Сохранить результат или пробросить исключение через вложенную очистку.
        private function nested(value:*):int {
            try {
                try {
                    order += "T";
                    raise(value);
                    return -1;
                } catch (meter:IMeter) {
                    order += "M";
                    return meter.offset(3);
                } catch (text:String) {
                    order += "S";
                    throw text + "!";
                } finally {
                    order += "F";
                }
            } catch (number:int) {
                order += "I";
                return number + 20;
            } catch (other:*) {
                order += "A";
                return 30;
            } finally {
                order += "Z";
            }
            return -9;
        }

        // EN: Exercise a clustered switch and its default and shared cases.
        // RU: Проверить плотный switch, общий случай и переход по умолчанию.
        private function dispatch(key:int):int {
            switch (key) {
            case 0: return 10;
            case 1:
            case 2: return 20;
            case 3: return 30;
            case 4: return 40;
            default: return -5;
            }
            return -9;
        }

        // EN: A return from cleanup takes precedence over either pending completion.
        // RU: Возврат из очистки заменяет как ожидающий возврат, так и исключение.
        private function replacedReturn(fail:Boolean):int {
            try {
                if (fail) {
                    raise("discarded");
                }
                return 1;
            } finally {
                return 50;
            }
        }

        // EN: Run cleanup when a loop continues or breaks across a protected range.
        // RU: Выполнить очистку при continue и break из защищённого диапазона.
        private function loopCleanup():int {
            var total:int = 0;
            for (var i:int = 0; i < 5; ++i) {
                try {
                    if (i == 1) {
                        continue;
                    }
                    if (i == 3) {
                        break;
                    }
                    total += i;
                } finally {
                    total += 10;
                }
            }
            return total;
        }

        // EN: A wildcard catches the original null without converting it.
        // RU: Обработчик со звёздочкой получает исходный null без преобразования.
        private function nullHandled():Boolean {
            try {
                raise(null);
            } catch (value:*) {
                return value === null;
            }
            return false;
        }
    }
}
