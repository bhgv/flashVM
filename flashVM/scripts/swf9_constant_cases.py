# Copyright (c) 2026 bhgv
# EN: Build a SWF 9 oracle for scalar class literals decoded from the Player 9 SDK.
# RU: Построить эталон SWF 9 для скалярных констант классов из SDK Player 9.
import json
import math
import subprocess


CATALOGUE_CASE = "flashvm_swf9_player9_catalogue"  # CTest case checking SDK lookup and literals.


# EN: Convert one wire literal from the catalogue tool to a source literal. Values
# already belong to the SDK; this step does not consult the VM's native tables.
# RU: Преобразовать один литерал утилиты каталога в литерал исходника. Значения
# уже получены из SDK на предыдущем шаге.
def source_literal(kind, value):
    if kind == "string":
        return json.dumps(bytes.fromhex(value).decode("utf-8"), ensure_ascii=True)
    if kind == "number":
        number = float(value)
        if math.isnan(number):
            return "(0.0 / 0.0)"
        if math.isinf(number):
            return "(-1.0 / 0.0)" if number < 0 else "(1.0 / 0.0)"
        return repr(number)
    if kind == "boolean" and value in ("true", "false"):
        return value
    if kind == "null" and value == "null":
        return value
    raise ValueError(f"Unknown SDK literal {kind}: {value!r}")


# EN: Generate one literal comparison per trait. Resolve the class and computed
# property at run time, so Flex can only inline the SDK's expected operand.
# RU: Сформировать сравнение для каждого члена. Получать класс и вычисляемое
# свойство при выполнении, чтобы Flex мог встроить только эталонный операнд.
def check_literals(work, args, literals, compile_source):
    if not literals:
        raise ValueError("The Player 9 library contains no eligible scalar class literals")
    inputs = []
    expected = []
    for (owner, _, _, member, _), (kind, literal) in sorted(literals.items()):
        inputs.append(f"compare({json.dumps(owner)}, {json.dumps(member)}, {source_literal(kind, literal)});")
        expected.append(f"{owner}::{member}|ok")
    source = work / "Player9Constants.as"
    source.write_text("""package {
    import flash.display.Sprite;
    import flash.utils.getDefinitionByName;

    public class Player9Constants extends Sprite {
        public function Player9Constants() {
            %s
        }

        private function compare(className:String, member:String, expected:*):void {
            var label:String = className + "::" + member + "|";
            try {
                var owner:* = getDefinitionByName(className);
                var actual:* = owner[member];
                var equal:Boolean = actual === expected;
                if (typeof expected === "number") {
                    if (expected !== expected) {
                        equal = typeof actual === "number" && actual !== actual;
                    } else if (expected === 0) {
                        equal = equal && 1 / actual === 1 / expected;
                    }
                }
                trace(label + (equal ? "ok" : typeof actual + "|" + actual));
            } catch (error:Error) {
                trace(label + "error|" + error.errorID);
            }
        }
    }
}
""" % "\n            ".join(inputs), encoding="ascii")
    movie = compile_source(work, args.mxmlc, args.playerglobal, source)
    trace = work / "constants.txt"
    trace.write_text("\n".join(expected) + "\n", encoding="utf-8")
    actual = subprocess.check_output((args.runner, "--timeline", "1", movie), text=True, timeout=30)
    observed = actual.splitlines()
    if len(observed) != len(expected):
        raise RuntimeError(f"Expected {len(expected)} SDK literals, received {len(observed)} comparison results")
    mismatches = [line for line, correct in zip(observed, expected) if line != correct]
    if mismatches:
        raise RuntimeError("SDK literal mismatches:\n" + "\n".join(mismatches))
    subprocess.run((args.playback, trace, movie), check=True, timeout=30)
    print(f"{len(expected)} scalar class literals matched their SDK values")
