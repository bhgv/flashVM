// Copyright (c) 2026 bhgv
// EN: Look up a sibling SWF's definition through a shared application domain.
// RU: Найти определение другого SWF через общий домен приложений.
package demo
{
    import flash.display.Sprite;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;
    import demo.priorExport;
    import demo.priorCount;
    import demo.peerTyped;

    public class LoaderDomainPeer extends Sprite
    {
        public var accepted:LoaderBytesChild; /* Instance slot referring to the sibling SWF. */
        private static var retained:LoaderBytesChild = null; /* Static slot with an explicit default. */


        // EN: Check both reflection paths during first-frame construction.
        // RU: Проверить оба способа поиска при построении первого кадра.
        public function LoaderDomainPeer()
        {
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            var sibling:Class = domain.getDefinition("demo.LoaderBytesChild") as Class;
            trace("peer sees sibling", sibling != null, getDefinitionByName("demo::LoaderBytesChild") === sibling,
                domain.getDefinition("demo.LoaderDomainPeer") === LoaderDomainPeer);
            var shared:Function = domain.getDefinition("demo.peerExport") as Function;
            trace("public function", domain.hasDefinition("demo.peerExport"), shared === peerExport,
                getDefinitionByName("demo::peerExport") === shared, shared(6));
            var earlier:Function = demo.priorExport;
            trace("linked package function", demo.priorExport(6), earlier(9),
                earlier === domain.getDefinition("demo.priorExport"));
            var before:int = demo.priorCount;
            demo.priorCount = before + 38;
            trace("linked package slot", before, demo.priorCount,
                domain.getDefinition("demo.priorCount"), earlier(6));
            checkClass(sibling);
            checkAncestry(sibling);
        }


        // EN: Read the imported field through an accessor with an explicit result type.
        // RU: Прочитать импортированное поле через аксессор с явным типом результата.
        private function get current():LoaderBytesChild
        {
            return accepted;
        }


        // EN: Check defaults, assignments and a rejected dynamic write to imported slot types.
        // RU: Проверить умолчания, присваивания и отклонённую динамическую запись импортированного типа.
        private function checkSlots(instance:LoaderBytesChild):void
        {
            var captured:LoaderBytesChild;
            var reader:Function = function ():LoaderBytesChild
            {
                return captured;
            };
            trace("linked package slot defaults", current === null, retained === null, demo.peerTyped === null, reader() === null);
            accepted = instance;
            retained = instance;
            demo.peerTyped = instance;
            captured = instance;
            trace("linked package typed slots", current === instance, retained === instance,
                demo.peerTyped === instance, reader() === instance);
            var target:* = this;
            try
            {
                target["accepted"] = new Sprite();
                trace("unexpected slot write");
            }
            catch (error:TypeError)
            {
                trace("linked package slot type error", error.errorID, accepted === instance);
            }
        }


        // EN: Exercise lexical class identity, both kinds of type operands and the typed method.
        // RU: Проверить идентичность класса, оба вида типизации и сигнатуру метода.
        private function checkClass(reflected:Class):void
        {
            var token:Class = LoaderBytesChild;
            var instance:* = new LoaderBytesChild();
            var checked:Function = identity;
            trace("linked package class", token === reflected, instance instanceof reflected,
                instance is LoaderBytesChild, (instance as LoaderBytesChild) === instance,
                instance is token, (instance as token) === instance, new Sprite() is token);
            trace("linked package signature", checked(instance) === instance, checked() === null);
            try
            {
                checked(new Sprite());
                trace("wrong type accepted");
            }
            catch (error:TypeError)
            {
                trace("linked package type error", error.errorID);
            }
            try
            {
                throw instance;
            }
            catch (unrelated:Error)
            {
                trace("unexpected catch");
            }
            catch (external:LoaderBytesChild)
            {
                trace("linked package catch", external === instance);
                external = null;
                trace("linked package catch slot", external === null);
            }
            var other:Sprite = new Sprite();
            try
            {
                throw other;
            }
            catch (wrong:LoaderBytesChild)
            {
                trace("unexpected typed catch");
            }
            catch (fallback:Sprite)
            {
                trace("linked package catch falls through", fallback === other);
            }
            checkSlots(instance);
            checkMembers(instance, token);
            checkDynamic(instance, token);
        }


        // EN: Read, write and call public declarations through the peer's instance and class.
        // RU: Прочитать, изменить и вызвать открытые объявления экземпляра и класса другого SWF.
        private function checkMembers(instance:LoaderBytesChild, token:Class):void
        {
            var before:int = instance.product;
            var dynamicInstance:* = instance;
            var key:String = "product";
            dynamicInstance[key] = 8;
            var written:int = dynamicInstance[key];
            instance.quantity = 20;
            var getter:int = instance.quantity;
            var method:Function = instance.self;
            key = "offset";
            var direct:int = instance.offset(2);
            var computed:int = dynamicInstance[key](3);
            trace("linked instance members", before, written, getter, direct, computed,
                method() === instance, instance.inheritedValue());
            try
            {
                dynamicInstance.locked = 50;
                trace("unexpected constant write");
            }
            catch (error:ReferenceError)
            {
                trace("linked constant", error.errorID, instance.locked, "secret" in instance);
            }

            var beforeStatic:int = LoaderBytesChild.sharedCount;
            key = "sharedCount";
            token[key] = 10;
            var offsetShared:Function = LoaderBytesChild.offsetShared;
            trace("linked static members", beforeStatic, LoaderBytesChild.offsetShared(2),
                offsetShared(3), token[key]);
        }


        // EN: Check both public name forms against the loaded instance's dynamic storage.
        // RU: Проверить обе формы открытого имени в динамическом хранилище загруженного экземпляра.
        private function checkDynamic(instance:LoaderBytesChild, token:Class):void
        {
            var target:* = instance;
            var hidden:String = "hiddenMarker";
            target.liveMarker = 4;
            target[hidden] = 9;
            trace("linked public names", "product" in target, "sharedCount" in token, "secret" in target,
                target.hasOwnProperty(hidden), target[hidden]);
            target.setPropertyIsEnumerable(hidden, false);
            var keys:int = 0;
            for (var key:String in target)
            {
                if (key == "liveMarker")
                {
                    ++keys;
                }
            }
            var total:int = 0;
            for each (var item:* in target)
            {
                total += int(item);
            }
            trace("linked enumeration", keys, total, target.propertyIsEnumerable(hidden));
            var field:String = "product";
            trace("linked deletion", delete target[field], delete target.liveMarker, delete target[hidden],
                "liveMarker" in target, hidden in target, instance.product);
        }


        // EN: Check both plans' slots, virtual dispatch, super and the original base token.
        // RU: Проверить слоты обоих планов, виртуальный вызов, super и исходный класс базы.
        private function checkAncestry(token:Class):void
        {
            var derived:LoaderCrossDerived = new LoaderCrossDerived(100);
            var base:LoaderBytesChild = derived;
            var initial:int = base.product;
            base.quantity = 20;
            trace("cross SWF inheritance", derived is token, derived instanceof token,
                (derived as LoaderBytesChild) === derived, base.self() === derived, base.inheritedValue(), initial);
            trace("cross SWF dispatch", derived.localValue, base.product, derived.quantity,
                base.offset(2), base.dispatchOffset(3), base.product);
            var name:String = "product";
            var value:* = derived;
            value[name] = 50;
            trace("cross SWF fields", value[name], base.product, derived.localValue, derived.quantity);
            trace("cross SWF public names", name in value, value.hasOwnProperty(name),
                delete value[name], value[name], "secret" in value);
            var imported:LoaderSignatureValue = new LoaderSignatureValue();
            trace("cross SWF imported signature", base.retainSignature(imported) === imported, imported.marker);
            var contract:LoaderSignatureContract = derived;
            contract.contractValue = 15;
            trace("cross SWF interface", value is LoaderSignatureContract,
                (value as LoaderSignatureContract) === derived, base is LoaderPeerContract,
                new Sprite() is LoaderSignatureContract, contract.contractValue, derived.localValue,
                contract.retainSignature(imported) === imported, imported.marker);
        }


        // EN: Require an instance of the first SWF's class or null on entry and return.
        // RU: Требовать экземпляр класса первого SWF либо null на входе и выходе.
        private function identity(value:LoaderBytesChild = null):LoaderBytesChild
        {
            return value;
        }
    }
}
