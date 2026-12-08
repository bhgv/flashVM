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


// EN: Format copied Dis words and bytes without rounding their 64-bit patterns through AVM1 Number.
// RU: Форматировать слова и байты Dis без округления 64-битного представления через Number AVM1.
desktopWatchWordRadix = function(value, format) {
    var digits = "0123456789abcdef";
    var at = 2;
    var bytes = "";
    var decimal = [0];
    var valid = value.substr(0, 2) == "0x" && value.length >= 3 && value.length <= 18;
    while (valid && at < value.length) {
        var nibble = digits.indexOf(value.charAt(at));
        valid = nibble >= 0;
        if (valid && format == "Binary") {
            var bit = 8;
            while (bit) {
                if (bytes || (nibble & bit)) {
                    var digit = "0";
                    if (nibble & bit) {
                        digit = "1";
                    }
                    bytes = bytes + digit;
                }
                bit = bit >> 1;
            }
        }
        if (valid && format == "Decimal") {
            var carry = nibble;
            var place = 0;
            while (place < decimal.length || carry) {
                var product = ((decimal[place] || 0) << 4) + carry;
                decimal[place] = product % 10;
                carry = Math.floor(product / 10);
                place = place + 1;
            }
        }
        at = at + 1;
    }
    if (valid && format == "Decimal") {
        value = decimal.reverse().join("");
    }
    if (valid && format == "Binary") {
        value = "0b" + (bytes || "0");
    }
    return value;
};
