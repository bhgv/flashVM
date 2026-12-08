// Copyright (c) 2026 bhgv
// EN: Format copied floating point values with a bounded radix mantissa.
// RU: Показывать копии дробных значений с ограниченной длиной мантиссы.

desktopWatchRadix = function(number, base) {
    var digits = "0123456789abcdef";
    var prefix = "0x";
    if (base == 2) {
        prefix = "0b";
    }
    if (number < 0) {
        prefix = "-" + prefix;
    }
    var magnitude = Math.abs(number);
    var exponent = 0;
    var limit = Math.pow(base, 40);
    while (magnitude >= limit) {
        magnitude = magnitude / base;
        exponent = exponent + 1;
    }
    if (magnitude > 0 && magnitude < 1 / limit) {
        while (magnitude < 1) {
            magnitude = magnitude * base;
            exponent = exponent - 1;
        }
    }
    var whole = Math.floor(magnitude);
    var text = digits.charAt(whole % base);
    var remaining = Math.floor(whole / base);
    while (remaining > 0) {
        text = digits.charAt(remaining % base) + text;
        remaining = Math.floor(remaining / base);
    }
    var fraction = magnitude - whole;
    if (fraction) {
        text = text + ".";
        var at = 0;
        while (fraction && at < 64) {
            var scaled = fraction * base;
            var digit = Math.floor(scaled);
            text = text + digits.charAt(digit);
            fraction = scaled - digit;
            at = at + 1;
        }
        if (fraction) {
            text = text + "…";
        }
    }
    if (exponent) {
        text = text + " × " + base + "^" + exponent;
    }
    return prefix + text;
};
