// EN: Test branches, loop backedges and truthiness in the scalar AS3 compiler.
// RU: Проверить ветвления, циклы и приведение условий скалярного компилятора AS3.
var index:Number = 0;
var sum:Number = 0;
while (index < 9) {
    index += 1;
    if (index == 2) {
        continue;
    } else if (index == 6) {
        break;
    }
    if (index % 2) {
        sum += index;
    } else {
        sum += index * 10;
    }
}
trace(sum);
trace(index);
if (0 / 0) {
    trace(99);
} else {
    trace(42);
}
