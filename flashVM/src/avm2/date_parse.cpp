/* Copyright (c) 2026 bhgv
 * EN: Parse counted Flash-style calendar text without locale-dependent tokenization.
 * RU: Разбирать текст даты Flash с известной длиной без зависимого от локали разбиения.
 */
#include "date.hpp"
#include "../core/string_internal.hpp"
#include "../standard/date_constants.h"

namespace fvm_avm2
{
namespace
{
using fvm_date_calendar::Fields;
using fvm_date_calendar::Months;
using fvm_date_calendar::Weekdays;
const size_t TextLimit = 256; /* Enough for the Flash Date layouts and common numeric dates. */


/* EN: Recognize ASCII date tokens with a bounded cursor and explicit defaults.
 * RU: Распознавать токены даты ASCII с ограниченным курсором и заданными умолчаниями. */
class Parser
{
    const char *text_; /* Counted and borrowed AS3 text. */
    size_t size_;      /* Byte length of the input. */
    size_t at_;        /* First unconsumed byte. */
    Fields fields_;    /* Parsed parts, initially with an unset calendar date. */
    bool clock_;       /* The clock has already been read. */
    bool meridiem_;    /* A clock suffix was already applied. */
    bool zone_;        /* GMT, UTC or a numeric offset was given. */
    bool offset_;      /* A numeric offset was already parsed. */
    int east_;         /* Parsed UTC offset in minutes east of Greenwich. */


    /* EN: Inspect the next byte, using zero only as the end-of-input sentinel.
     * RU: Посмотреть следующий байт, используя ноль только для конца строки. */
    char next() const
    {
        return at_ < size_ ? text_[at_] : 0;
    }


    /* EN: Consume the specified punctuation when present.
     * RU: Пропустить указанный разделитель при его наличии. */
    bool accept(char expected)
    {
        if (next() != expected)
        {
            return false;
        }
        ++at_;
        return true;
    }


    /* EN: Test whether a token is a digit. / RU: Проверить, является ли байт цифрой. */
    static bool digit(char ch)
    {
        return ch >= '0' && ch <= '9';
    }


    /* EN: Test whether a token is an ASCII letter.
     * RU: Проверить, является ли байт латинской буквой. */
    static bool alpha(char ch)
    {
        return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
    }


    /* EN: Consume an integer bounded before its next multiply.
     * RU: Прочитать целое с проверкой диапазона до умножения. */
    bool number(int &out)
    {
        if (!digit(next()))
        {
            return false;
        }
        out = 0;
        while (digit(next()))
        {
            const int d = next() - '0';
            if (out > (FVM_DATE_WORKING_YEAR_LIMIT - d) / 10)
            {
                return false;
            }
            out = out * 10 + d;
            ++at_;
        }
        return true;
    }


    /* EN: Match an entire named token. / RU: Сопоставить весь именованный токен. */
    bool token(size_t first, const char *expected) const
    {
        const size_t count = std::strlen(expected);
        return at_ - first == count && std::memcmp(text_ + first, expected, count) == 0;
    }


    /* EN: Read a Flash month, weekday, time-zone name or meridiem suffix.
     * RU: Прочитать месяц, день недели, часовой пояс или обозначение AM/PM. */
    bool word()
    {
        const size_t first = at_;
        while (alpha(next()))
        {
            ++at_;
        }
        for (size_t month = 0; month < 12; ++month)
        {
            if (token(first, Months[month]) && fields_.month < 0)
            {
                fields_.month = static_cast<double>(month);
                return true;
            }
        }
        for (size_t day = 0; day < 7; ++day)
        {
            if (token(first, Weekdays[day]))
            {
                return true;
            }
        }
        if (!zone_ && (token(first, "GMT") || token(first, "UTC")))
        {
            zone_ = true;
            return true;
        }
        const bool pm = token(first, "PM");
        if (!meridiem_ && clock_ && fields_.hour > 0 && fields_.hour <= 12 && (pm || token(first, "AM")))
        {
            fields_.hour = static_cast<int>(fields_.hour) % 12 + (pm ? 12 : 0);
            meridiem_ = true;
            return true;
        }
        return false;
    }


    /* EN: Read the minutes and optional seconds following the hour.
     * RU: Прочитать минуты и необязательные секунды после часа. */
    bool clock(int hour)
    {
        int minute, second = 0;
        if (clock_ || hour > 23 || !number(minute) || minute > 59 ||
            (accept(':') && (!number(second) || second > 59)))
        {
            return false;
        }
        fields_.hour = hour;
        fields_.minute = minute;
        fields_.second = second;
        clock_ = true;
        return true;
    }


    /* EN: Read month/day/year when the first slash has already been consumed.
     * RU: Прочитать месяц/день/год после первого разделителя. */
    bool slash_date(int month)
    {
        int day, year;
        if (fields_.month >= 0 || fields_.day >= 0 || fields_.year >= 0 ||
            month < 1 || month > 12 || !number(day) || !accept('/') || !number(year))
        {
            return false;
        }
        fields_.month = month - 1;
        fields_.day = day;
        fields_.year = year;
        return true;
    }


    /* EN: Assign a numeric token to a date field or start a day/time subpattern.
     * RU: Отнести числовой токен к полю даты либо начать чтение даты или времени. */
    bool numeric()
    {
        const size_t start = at_;
        int n;
        if (!number(n))
        {
            return false;
        }
        if (accept('/'))
        {
            return slash_date(n);
        }
        if (accept(':'))
        {
            return clock(n);
        }
        if (fields_.day < 0 && n >= 1 && n <= 31 && at_ - start < 3)
        {
            fields_.day = n;
            return true;
        }
        if (fields_.year < 0)
        {
            fields_.year = n;
            return true;
        }
        return false;
    }


    /* EN: Read a signed numeric offset of the form H, HHMM or HH:MM.
     * RU: Прочитать знаковое числовое смещение вида H, HHMM или HH:MM. */
    bool timezone()
    {
        const bool west = next() == '-';
        ++at_;
        const size_t start = at_;
        int n, hours, minutes = 0;
        if (offset_ || !number(n))
        {
            return false;
        }
        if (accept(':'))
        {
            hours = n;
            if (!number(minutes))
            {
                return false;
            }
        }
        else
        {
            const bool short_offset = at_ - start <= 2 && n < 24;
            hours = short_offset ? n : n / 100;
            minutes = short_offset ? 0 : n % 100;
        }
        if (hours > 23 || minutes > 59)
        {
            return false;
        }
        east_ = (hours * 60 + minutes) * (west ? -1 : 1);
        zone_ = offset_ = true;
        return true;
    }

  public:


    /* EN: Borrow one counted string for a calendar parse.
     * RU: Заимствовать одну строку с известной длиной для разбора даты. */
    Parser(const char *text, size_t size)
        : text_(text), size_(size), at_(0), fields_(), clock_(false), meridiem_(false),
          zone_(false), offset_(false), east_(0)
    {
        fields_.year = fields_.month = fields_.day = -1;
    }


    /* EN: Return UTC milliseconds, or leave out as NaN when the date text is invalid.
     * RU: Вернуть миллисекунды UTC либо оставить NaN в out при некорректной строке. */
    FVM_Result read(double &out)
    {
        while (at_ < size_)
        {
            const char ch = next();
            bool valid = true;
            if (ch == ' ' || ch == ',' || ch == '\t' || ch == '\r' || ch == '\n')
            {
                ++at_;
            }
            else if (digit(ch))
            {
                valid = numeric();
            }
            else if (ch == '+' || ch == '-')
            {
                valid = timezone();
            }
            else
            {
                valid = alpha(ch) && word();
            }
            if (!valid)
            {
                return FVM_OK;
            }
        }
        if (fields_.year < 0 || fields_.month < 0 || fields_.day < 1 || fields_.day > 31)
        {
            return FVM_OK;
        }
        if (fields_.year < FVM_DATE_LEGACY_YEAR_CEILING)
        {
            fields_.year += FVM_DATE_LEGACY_YEAR_BASE;
        }
        if (!zone_)
        {
            return fvm_date_calendar::normalized_utc(fields_, out);
        }
        out = fvm_date_calendar::clip(fvm_date_calendar::make(fields_) -
            east_ * FVM_DATE_MS_PER_MINUTE) + 0.0;
        return FVM_OK;
    }
};
}


/* EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result parse_date(const FVM_Value &text, double &out)
{
    size_t size = fvm_string_size(text);
    out = fvm_date_calendar::invalid();
    if (size > TextLimit)
    {
        return FVM_OK;
    }
    Parser parser(text.string, size);
    return parser.read(out);
}
}
