// Copyright (c) 2026 bhgv
// EN: Call an authored native ABC class across the project and Flex boundary.
// RU: Вызвать класс нативного ABC через границу проекта и Flex.
package art
{
    import flash.utils.getDefinitionByName;
    import rules.IReading;
    import rules.IScore;

    // EN: Construct the project's rule with two numbers and read its score.
    // RU: Создать правило проекта с двумя числами и прочитать результат.
    public function ruleScore(quantity:Number, discount:Number):Number
    {
        var Rule:Class = getDefinitionByName("rules.Score") as Class;
        var rule:IScore = new Rule(quantity, discount);
        var reading:IReading = rule;
        reading.setReading(rule.score(2));
        reading.amount = reading.total() - quantity;
        return reading.amount - 2;
    }
}
