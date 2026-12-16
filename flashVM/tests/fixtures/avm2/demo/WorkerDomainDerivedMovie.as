// Copyright (c) 2026 bhgv
// EN: Publish the subclass independently of its base plan.
// RU: Опубликовать подкласс отдельно от плана его базы.
package demo
{
    import flash.display.Sprite;

    public class WorkerDomainDerivedMovie extends Sprite
    {
        public var derivedType:Class = CrossWorkerDerived;
    }
}
