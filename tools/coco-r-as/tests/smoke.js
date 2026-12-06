// Copyright (c) 2026 bhgv
// EN: Exercise generated scanner and parser actions in the shared AS1/AS2 syntax subset.
// RU: Проверить сгенерированный сканер и действия в общем подмножестве синтаксиса AS1/AS2.
const vm = require('node:vm');
const {execFileSync} = require('node:child_process');


// EN: Check both AVM1 source profiles for declarations, literal tokens and recovery.
// RU: Проверить объявления, литералы и восстановление для обоих профилей исходника AVM1.
function main(generator, grammar) {
    for (const profile of ['--as1', '--as2']) {
        const source = execFileSync(generator, [profile, grammar], {encoding: 'utf8'});
        const context = vm.createContext({});
        vm.runInContext(source, context, {timeout: 2000});
        const declarations = [];
        const actions = {declare(name, type) { declarations.push(`${name}:${type}`); }};
        const good = context.BindingsParse('var first:Type; /* outer /* nested */ */\nvar second2:T;', actions);
        if (good.length || declarations.join(',') !== 'first:Type,second2:T') {
            throw new Error(`${profile}: scanner, parser or semantic action differs`);
        }
        const bad = context.BindingsParse('var name Type;\n/* missing close', actions);
        if (!bad.length || bad[0][1] !== 1 || bad[0][2] !== 10) {
            throw new Error(`${profile}: expected diagnostic at line 1 column 10`);
        }
    }
    const as3 = execFileSync(generator, ['--as3', grammar], {encoding: 'utf8'});
    if (!as3.includes('public class BindingsParser') || !as3.includes('public static function parse(')) {
        throw new Error('AS3 package entry point is missing');
    }
}

main(process.argv[2], process.argv[3]);
