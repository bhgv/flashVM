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
for (index = 4; index > 0; --index) {
    if (index == 3) {
        continue;
    }
    sum += index;
}
for (; index < 3; index++) {
    if (index == 2) {
        break;
    }
    sum += index;
}
trace(sum);
trace(index);
trace(0 ? 99 : 1 ? sum : 10);
trace((0 / 0) ? 5 : 6);
for (var counter:Number = 0, weight:Number = 1; counter < 3; ++counter, weight *= 2) {
    if (counter == 1) {
        continue;
    }
    sum += weight;
}
trace(sum);
trace(counter + weight);

var value:Number = 2;
trace(value++ * 10 + ++value);
trace(value);

var flag:Boolean = 0;
var ready = true;
trace(flag);
for (var keep:Boolean = true; keep;) {
    flag = value;
    keep = false;
}
trace(flag && ready);
ready = 0 / 0;
trace(ready);
trace(!value);
value += value++;
trace(value);
trace(0 ? ++value : value--);
trace(value);
if (value < 0 && ++value > 0) {
    trace(99);
}
if (value > 0 || --value > 0) {
    trace(value);
}
for (; value-- > 4;) {
    trace(value);
}
trace(value);

trace(0 || 12);
trace((0 / 0) || 13);
trace(5 && 9);
trace(1 || ++value);
trace(0 && ++value);
trace(value);
trace(1 / (-0 && ++value));
var selected:Boolean = value > 0 ? ready : true;
trace(selected);
trace(0 ? false : 1 ? true : false);

var post:Number = 0;
var total:Number = 0;
var tests:Number = 0;
do {
    ++post;
    if (post == 2) {
        continue;
    } else if (post == 4) {
        break;
    }
    total += post;
} while (++tests < 5);
trace(post);
trace(tests);
trace(total);
do {
    total += 10;
} while (false);
trace(total);
do {
    total += 10;
    break;
} while (++tests);
trace(total);
trace(tests);

var nested:Number = 0;
do {
    do {
        ++nested;
        break;
    } while (false);
    if (nested == 2) {
        break;
    }
} while (true);
trace(nested);
