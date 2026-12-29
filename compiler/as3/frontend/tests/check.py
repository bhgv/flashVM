"""AS3 syntax acceptance is separate from FIR/backend semantics."""

from pathlib import Path
import subprocess
import sys
import tempfile

exe = sys.argv[1]
good = [
    "CONFIG::debug { var x=1; trace(x); }",
    "class C { CONFIG::debug { public var x:int; public function f():void {} } }",
    "CONFIG::debug { CONFIG::verbose { trace(1); } } ns::call();",
    "var v:Vector.<int>=new <int>[1,2,3]; trace(new <int>[1,2][0]);",
    "var v=new <Vector.<int>>[new <int>[1], new <int>[2],];",
    "var v=new <int>[];",
    'include "defs.as"; class C {}',
    'include /* path */ "defs.as"\nvar x=1;',
    "var include=1; include(2); obj.include();",
    "dynamic class C { function f():Object { var dynamic:Object = this; return dynamic; } }",
    "var dynamic:Object = {}; dynamic.ns::field = 1; dynamic: while(true) break dynamic;",
    "",
    "package { public class Main { public function Main() {} } }",
    "package demo.core { import flash.display.*; public class C extends Sprite implements I { private var n:Number = 1; public function f(x:int):Number { return x + n; } } }",
    "public interface I extends J { function f(x:int):Number; }",
    "var x:* = null; const y:Number = 2; x = y as Number; trace(x is Number);",
    "class C { override public function f():void {} protected var x:int; }",
    "if (true) { trace(1); } else trace(2);",
    "for (var i:int = 0; i < 10; i++) trace(i);",
    "try { throw 1; } catch(e:Error) { trace(e); } finally {}",
    "package p { public function f(x:Number=1,...args):void {} public const N:int=1; }",
    "class C { public function get value():Number { return 1; } public function set value(x:Number):void {} }",
    'namespace custom = "urn:custom"; use namespace custom; custom::f(); obj.custom::value = 1;',
    "class C { public namespace custom; custom function f():void {} use namespace custom; }",
    "for each (var item:* in items) trace(item);",
    "var each:Number = 1; each++;",
    "try {} catch(e:TypeError) {} catch(e:Error) {} finally {}",
    "function f(a:Number=1,b:Number=2,...rest:Array):void {}",
    "// EOF comment",
    "/* stars **/ var x:Number = 1;",
]
good += [
    "var x:Vector.<int>;",
    "var x:Vector.<Vector.<int>>;",
    "var x:Vector.<Vector.<Vector.<int>>>;",
    "var x:Vector.<int>=new Vector.<int>();",
    "function f(v:Vector.<Vector.<int>>):Vector.<int>{return v[0]}",
    '[Event(name="x",type="flash.events.Event")] public class C { [Bindable] public var x:int; }',
    '[A][B("x")] class C {}',
    "var a=[1,2]; a[0];",
    'var r=/[a-z\\/]+/gim; r.test("abc");',
    "var r=/=x/;",
    "var r=/a\\/b/sx;",
    "var x=a / b / c; x /= 2;",
    "var o={class:1,default:2}; trace(o.class,o.default);",
]
good += [
    "var x=<xml/>;",
    'var x=<root a="x"><child>{1+2}</child></root>;',
    "var x=<><a/><b/></>;",
    "var x=<{tag} {name}={value}><item>{f(/x/g)}</item></{tag}>;",
    "var x=<a><!-- comment --><![CDATA[<text>]]><?p test?></a>; trace(x..item, x.@id, x.ns::*, x.(a>1));",
    "var x=<a>{<b/>}</a>;",
    'default xml namespace = "urn:x"; var xml=<a/>;',
    'switch(x){case 1: default xml namespace="x"; break; default:break;}',
]
good += [
    p.read_text() for p in sorted((Path(__file__).resolve().parents[2] / "examples").glob("*.as"))
]
good += ["function many(" + ",".join("p%d:Number" % i for i in range(2000)) + "):void {}"]
good += [
    "var x:* = root?.a?.b ?? backup();",
    "trace(item?.get(answer()));",
    "var x:Number = flag?.5:1;",
    "var found:* = x ?? y ?? backup();",
    "var a:* = (0 ?? 1) ? left : (right ?? null);",
    "var x:* = false ?? (sideEffect() || 0);",
]
bad = [
    "trace(item?.);",
    "trace(item? .name);",
    "var broken:* = value ?? ;",
    "var broken:* = ?? value;",
    "var broken:* = a ? ? b;",
    "CONFIG::debug { var x=; }",
    "class C { CONFIG::debug { trace(1); } }",
    "var v=new <int>[,1];",
    "var v=new <int>[1,,2];",
    "var v=new <>[1];",
    "var x=<a></b>;",
    "var x=<a>;",
    "var x=<a x=bare/>;",
    "var x=<a>{1+}</a>;",
    "var x=<a><!--oops</a>;",
    "trace(@@id);",
    'default invalid namespace="x";',
    "var x:Vector.<>;",
    "var x:Vector.<int,Number>;",
    "var x:Vector.<Vector.<int>;",
    "[Event(] class C {}",
    "[Event] x();",
    "var r=/[abc/;",
    "var r=/abc/gg;",
    "var r=/abc/q;",
    "var r=/abc\n/;",
    "function f(...rest,x:Number):void {}",
    "function f(a:Number=1,b:Number):void {}",
    "function f(a:Number,):void {}",
    "function f(...args=1):void {}",
    "for each(var x=0;x<3;x++) f();",
    "class * {}",
    "class void {}",
    "var x:void;",
    "function f(x:void):void {}",
    "package * {}",
    "class C { function first second():void {} }",
    "class C { unknown(); }",
    'namespace = "urn:x";',
    "use namespace ;",
    "ns::;",
    "package x { class C {",
    "package { import ; }",
    "class C extends A, B {}",
    "var x: = 1;",
    "const = 2;",
    "interface I { function f() {} }",
    "/* missing",
    "var x = 1; @",
    "package x { class C {} } trailing nonsense",
    "var x = ;",
    "trace(1 add 2);",
    "trace(1 eq 2);",
]
# XML references, UTF-8 names and delimiters are checked in raw XML mode.
good += [
    'var x=<корень имя="&quot;&#65;&#x1F600;">&amp;&custom;</корень>;',
    "var x=<a><!-- a-b --><![CDATA[&raw;]]><?target data?></a>;",
    "var x=<a>&#9;&#10;&#13;&#x10FFFF;</a>;",
]
bad += [
    "var x=<{tag}></>;",
    "var x=<></ >;",
    'var x=<a><?xml version="1.0"?></a>;',
    "var x=<a>&missing</a>;",
    "var x=<a>&;</a>;",
    "var x=<a>&#;</a>;",
    "var x=<a>&#x;</a>;",
    "var x=<a>&#0;</a>;",
    "var x=<a>&#xD800;</a>;",
    "var x=<a>&#x110000;</a>;",
    "var x=<a>&#999999999999999999999;</a>;",
    'var x=<a p="&bad"/>;',
    "var x=<a><!--bad--comment--></a>;",
    "var x=<a>]]></a>;",
    "var x=<></{tag}>;",
    "var x=<a><??></a>;",
    "var x=<a><?1target?></a>;",
    "var x=<\u0301bad/>;",
    "var x=<a>\x01</a>;",
]
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / "input.as"
    for accepted, cases in [(True, good), (False, bad)]:
        for source in cases:
            path.write_text(source)
            run = subprocess.run([exe, str(path)], capture_output=True, timeout=10)
            if not (run.returncode == (0 if accepted else 1)):
                raise AssertionError((source, run.returncode, run.stderr))
    for data in [b"// \xff", b"var x = 1;\0"]:
        path.write_bytes(data)
        if not (subprocess.run([exe, str(path)], capture_output=True).returncode == 1):
            raise AssertionError("condition check failed: compiler/as3/frontend/tests/check.py:154")
print(f"{len(good)+len(bad)+2} syntax cases; no semantic/backend claim")

# Help/version are successful commands, never treated as input filenames.
for option in ("--help", "--version"):
    result = subprocess.run([sys.argv[1], option], capture_output=True, timeout=5)
    if not (result.returncode == 0 and result.stdout):
        raise AssertionError("condition check failed: compiler/as3/frontend/tests/check.py:160")
    if not (
        b"ERROR: AddressSanitizer" not in result.stderr and b"runtime error:" not in result.stderr
    ):
        raise AssertionError("condition check failed: compiler/as3/frontend/tests/check.py:161")
