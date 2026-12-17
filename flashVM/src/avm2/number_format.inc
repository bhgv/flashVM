/* Copyright (c) 2026 bhgv
 * EN: Round the exact binary value to a requested decimal layout without libc locale or rounding state.
 * RU: Округлить точное двоичное значение в десятичную запись независимо от локали и режима округления libc.
 */
#define FVM_AVM2_FRACTION_DIGITS_MAX 20 /* Player 9 fixed and exponential precision. */
#define FVM_AVM2_SIGNIFICANT_DIGITS_MAX 21 /* Player 9 toPrecision precision. */
#define FVM_AVM2_PRECISION_MIN_EXPONENT (-6) /* Smallest exponent displayed in fixed precision notation. */
#define FVM_AVM2_FIXED_MAGNITUDE_LIMIT 1e21 /* Use ordinary conversion from this magnitude. */
#define FVM_AVM2_NUMBER_FORMAT_RANGE 1002 /* Invalid fractional or significant digit count. */

enum DecimalFormat
{
    NoDecimalFormat, /* Value or radix formatting. */
    FixedDecimal, /* Count digits after the decimal point. */
    ExponentialDecimal, /* One leading digit and an exponent. */
    SignificantDecimal /* Keep a fixed number of significant digits. */
};


/* EN: Identify a decimal format by its exact ActionScript name.
 * RU: Определить формат по точному имени метода ActionScript. */
DecimalFormat decimal_format(const FVM_Value &name)
{
    if (core_name(name, "toFixed"))
    {
        return FixedDecimal;
    }
    if (core_name(name, "toExponential"))
    {
        return ExponentialDecimal;
    }
    return core_name(name, "toPrecision") ? SignificantDecimal : NoDecimalFormat;
}


/* EN: Maintain an exact bounded base-10 integer. The number of decimal digits
 * cannot exceed the number of binary scaling steps plus the significand size.
 * RU: Хранить точное ограниченное целое по основанию 10. Число цифр ограничено
 * числом двоичных шагов масштабирования и разрядностью мантиссы. */
struct DecimalDigits
{
    unsigned char digits[std::numeric_limits<double>::max_exponent -
        std::numeric_limits<double>::min_exponent +
        std::numeric_limits<double>::digits]; /* Least significant digit first. */
    int count;    /* Populated digits, including one for zero. */
    int exponent; /* Power of ten at the most significant digit. */


    /* EN: Prepare an exact zero. / RU: Подготовить точный ноль. */
    DecimalDigits() : count(1), exponent(0)
    {
        digits[0] = 0;
    }


    /* EN: Multiply all digits with a carry from the preceding digit.
     * RU: Умножить цифры с переносом от предыдущего разряда. */
    void multiply(unsigned long factor, unsigned long carry)
    {
        for (int i = 0; i < count; ++i)
        {
            const unsigned long product = factor * digits[i] + carry;
            digits[i] = static_cast<unsigned char>(product % 10);
            carry = product / 10;
        }
        while (carry)
        {
            digits[count++] = static_cast<unsigned char>(carry % 10);
            carry /= 10;
        }
    }


    /* EN: Extract the binary significand exactly, and use 2^-n = 5^n / 10^n.
     * RU: Точно извлечь двоичную мантиссу и применить 2^-n = 5^n / 10^n. */
    void convert(double magnitude)
    {
        int power = 0;
        double fraction = std::frexp(magnitude, &power);
        while (fraction > 0)
        {
            fraction *= 2;
            const unsigned int bit = static_cast<unsigned int>(fraction);
            multiply(2, bit);
            fraction -= bit;
            --power;
        }
        const unsigned int factor = power < 0 ? 5 : 2;
        int steps = power < 0 ? -power : power;
        /* Apply exact powers in batches. The largest product with a decimal digit
         * and carry is below 10 * 5^8 and fits even when unsigned long is 32 bits.
         * Применить точные степени пакетами. Произведение с цифрой и переносом
         * меньше 10 * 5^8 и помещается в 32-битный unsigned long. */
        const int batch = 8;
        const unsigned long scale = power < 0 ? 390625UL : 256UL;
        while (steps >= batch)
        {
            multiply(scale, 0);
            steps -= batch;
        }
        for (int i = 0; i < steps; ++i)
        {
            multiply(factor, 0);
        }
        exponent = count - 1 + (power < 0 ? power : 0);
    }


    /* EN: Return one digit at a position counted from the most significant end.
     * RU: Вернуть цифру с позиции, отсчитанной от старшего разряда. */
    unsigned int at(int index) const
    {
        return index >= 0 && index < count ? digits[count - 1 - index] : 0;
    }


    /* EN: Round once at the requested decimal digit, carrying through leading nines.
     * RU: Округлить один раз у заданного разряда, передав перенос через девятки. */
    void round(int retained)
    {
        if (retained <= 0)
        {
            digits[0] = retained == 0 && at(0) >= 5 ? 1 : 0;
            count = 1;
            exponent = digits[0] ? exponent + 1 : 0;
            return;
        }
        if (retained >= count)
        {
            return;
        }
        const bool increment = at(retained) >= 5;
        int offset = count - retained;
        for (int i = 0; i < retained; ++i)
        {
            digits[i] = digits[offset + i];
        }
        count = retained;
        if (increment)
        {
            multiply(1, 1);
            if (count > retained)
            {
                ++exponent;
            }
        }
    }
};


/* EN: Write signed exponent text without leading zeros.
 * RU: Записать знак и показатель степени без ведущих нулей. */
char *exponent_text(char *out, int exponent)
{
    *out++ = 'e';
    *out++ = exponent < 0 ? '-' : '+';
    unsigned int power = static_cast<unsigned int>(exponent < 0 ? -exponent : exponent);
    char digits[std::numeric_limits<unsigned int>::digits10 + 1];
    size_t position = sizeof(digits);
    do
    {
        digits[--position] = static_cast<char>('0' + power % 10);
        power /= 10;
    } while (power);
    while (position < sizeof(digits))
    {
        *out++ = digits[position++];
    }
    return out;
}


/* EN: Round and emit decimal digits for a finite input whose argument was validated.
 * RU: Округлить и вывести десятичные цифры конечного числа после проверки аргумента. */
FVM_Result format_decimal(FVM_Context *context, const FVM_Value &receiver, DecimalFormat mode,
    unsigned int parameter, FVM_Value &out)
{
    const double value = receiver.number;
    const double magnitude = std::fabs(value);
    if (value != value || magnitude == std::numeric_limits<double>::infinity() ||
        (mode == FixedDecimal && magnitude >= FVM_AVM2_FIXED_MAGNITUDE_LIMIT))
    {
        return fvm_value_to_string(context, &receiver, &out);
    }
    DecimalDigits decimal;
    decimal.convert(magnitude);
    const int significant = static_cast<int>(parameter) + (mode == ExponentialDecimal ? 1 : 0);
    decimal.round(mode == FixedDecimal ? decimal.exponent + 1 + significant : significant);
    const bool exponential = mode == ExponentialDecimal ||
        (mode == SignificantDecimal &&
            (decimal.exponent < FVM_AVM2_PRECISION_MIN_EXPONENT || decimal.exponent >= significant));
    const int leading = exponential ? 1 : decimal.exponent < 0 ? 1 : decimal.exponent + 1;
    const int fraction = mode == FixedDecimal ? static_cast<int>(parameter) :
        exponential ? significant - 1 : significant - decimal.exponent - 1;
    const int start = exponential ? 0 : decimal.exponent + 1 - leading;
    char text[64];
    char *end = text;
    if (value < 0)
    {
        *end++ = '-';
    }
    for (int i = 0; i < leading + fraction; ++i)
    {
        if (i == leading)
        {
            *end++ = '.';
        }
        *end++ = static_cast<char>('0' + decimal.at(start + i));
    }
    if (exponential)
    {
        end = exponent_text(end, decimal.exponent);
    }
    FVM_Value borrowed;
    const FVM_Result result = fvm_value_string_bytes(&borrowed, text, end - text);
    return result == FVM_OK ? fvm_value_to_string(context, &borrowed, &out) : result;
}
