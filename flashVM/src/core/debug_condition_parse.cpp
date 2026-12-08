/* Copyright (c) 2026 bhgv
 * EN: Parse side-effect-free debugger conditions independently of the ActionScript compiler.
 * RU: Разбирать условия отладчика без побочных эффектов отдельно от компилятора ActionScript.
 */
#include "debug_condition.hpp"
#include "flashvm/source_debug.h"
#include <cstdlib>
#include <cstring>

namespace
{
const unsigned MaxNodes = 64; /* Maximum operators and operands in one condition. */
const unsigned MaxDepth = 16; /* Maximum nesting of parentheses and negation. */


/* EN: Recognize decimal digits without consulting the process locale.
 * RU: Распознать десятичную цифру без настроек локали процесса. */
bool digit(char ch)
{
    return ch >= '0' && ch <= '9';
}


/* EN: Recognize an ASCII identifier start or a UTF-8 byte in an authored name.
 * RU: Распознать начало идентификатора ASCII или байт UTF-8 в имени. */
bool name_start(char ch)
{
    return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_' || ch == '$' ||
        static_cast<unsigned char>(ch) >= 128;
}


/* EN: Borrow one bounded expression while constructing a private tree.
 * RU: Заимствовать ограниченное выражение при построении отдельного дерева. */
class Parser
{
    const char *at_; /* Next unread byte. */
    const char *end_; /* One past the last byte. */
    FVM_DebugCondition &condition_; /* Private result until the entire input succeeds. */

    /* EN: Skip horizontal whitespace before a token.
     * RU: Пропустить горизонтальные пробелы перед токеном. */
    void spaces()
    {
        while (at_ < end_ && (*at_ == ' ' || *at_ == '\t'))
        {
            ++at_;
        }
    }

    /* EN: Consume the exact token spelling if it follows horizontal whitespace.
     * RU: Прочитать точное написание токена после горизонтальных пробелов. */
    bool take(const char *token)
    {
        spaces();
        const size_t count = std::strlen(token);
        if (count > static_cast<size_t>(end_ - at_) || std::memcmp(at_, token, count))
        {
            return false;
        }
        at_ += count;
        return true;
    }

    /* EN: Add a node or signal an expression beyond the evaluation budget.
     * RU: Добавить узел или сообщить о превышении предела вычисления. */
    unsigned add(const FVM_DebugTestNode &node)
    {
        if (condition_.nodes.size() == MaxNodes)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        condition_.nodes.push_back(node);
        return static_cast<unsigned>(condition_.nodes.size() - 1);
    }

    /* EN: Append one operator over the already parsed children.
     * RU: Добавить оператор над уже разобранными потомками. */
    unsigned operation(FVM_DebugTestOp op, unsigned left, unsigned right)
    {
        FVM_DebugTestNode node = FVM_DebugTestNode();
        node.op = op;
        node.left = left;
        node.right = right;
        return add(node);
    }

    /* EN: Read a counted name, leaving the next punctuation where it was.
     * RU: Прочитать имя, оставив следующий знак пунктуации на месте. */
    void name()
    {
        if (at_ == end_ || !name_start(*at_))
        {
            throw FVM_INVALID_ARGUMENT;
        }
        ++at_;
        while (at_ < end_ && (name_start(*at_) || digit(*at_)))
        {
            ++at_;
        }
    }

    /* EN: Parse a classic decimal with an optional fraction and exponent.
     * RU: Разобрать десятичное число с необязательной дробью и степенью. */
    void number(FVM_Value &value)
    {
        const char *start = at_;
        if (*at_ == '-' || *at_ == '+')
        {
            ++at_;
        }
        size_t digits = 0;
        while (at_ < end_ && digit(*at_))
        {
            ++at_;
            ++digits;
        }
        if (at_ < end_ && *at_ == '.')
        {
            ++at_;
            while (at_ < end_ && digit(*at_))
            {
                ++at_;
                ++digits;
            }
        }
        if (!digits)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        if (at_ < end_ && (*at_ == 'e' || *at_ == 'E'))
        {
            ++at_;
            if (at_ < end_ && (*at_ == '+' || *at_ == '-'))
            {
                ++at_;
            }
            const char *exponent = at_;
            while (at_ < end_ && digit(*at_))
            {
                ++at_;
            }
            if (exponent == at_)
            {
                throw FVM_INVALID_ARGUMENT;
            }
        }
        const fvm_detail::string counted(start, static_cast<size_t>(at_ - start));
        char *parsed = 0;
        const double magnitude = std::strtod(counted.c_str(), &parsed);
        if (!parsed || *parsed)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        fvm_value_number(&value, magnitude);
    }

    /* EN: Copy quoted bytes with explicit escapes and no evaluation.
     * RU: Скопировать строку в кавычках с явными экранированиями. */
    void quoted(FVM_DebugTestNode &node)
    {
        const char quote = *at_++;
        char escaped[FVM_DEBUG_CONDITION_MAX];
        size_t used = 0;
        while (at_ < end_ && *at_ != quote)
        {
            char byte = *at_++;
            if (byte == '\\' && at_ < end_)
            {
                byte = *at_++;
                if (byte != quote && byte != '\\')
                {
                    throw FVM_INVALID_ARGUMENT;
                }
            }
            escaped[used++] = byte;
        }
        if (at_ == end_)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        ++at_;
        node.literal.type = FVM_VALUE_STRING;
        node.text = fvm_detail::string(escaped, used);
    }

    /* EN: Load one path or literal. A member can be a name or an array index.
     * RU: Разобрать путь или литерал. Допустим член по имени или индекс массива. */
    unsigned operand()
    {
        spaces();
        if (at_ == end_)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        FVM_DebugTestNode node = FVM_DebugTestNode();
        node.op = FVM_TEST_LITERAL;
        if (*at_ == '"' || *at_ == '\'')
        {
            quoted(node);
        }
        else if (digit(*at_) || *at_ == '-' || *at_ == '+' || *at_ == '.')
        {
            number(node.literal);
        }
        else
        {
            const char *start = at_;
            name();
            node.text = fvm_detail::string(start, static_cast<size_t>(at_ - start));
            if (node.text == "true" || node.text == "false")
            {
                fvm_value_boolean(&node.literal, node.text == "true");
            }
            else if (node.text == "null" || node.text == "undefined")
            {
                node.literal.type = node.text == "null" ? FVM_VALUE_NULL : FVM_VALUE_UNDEFINED;
            }
            else
            {
                node.op = node.text == "$return" ? FVM_TEST_RETURN : FVM_TEST_PATH;
                condition_.at_return = condition_.at_return || node.op == FVM_TEST_RETURN;
                while (at_ < end_ && (*at_ == '.' || *at_ == '['))
                {
                    if (*at_++ == '.')
                    {
                        name();
                    }
                    else
                    {
                        const char *index = at_;
                        while (at_ < end_ && digit(*at_))
                        {
                            ++at_;
                        }
                        if (at_ == index || at_ == end_ || *at_++ != ']')
                        {
                            throw FVM_INVALID_ARGUMENT;
                        }
                    }
                }
                node.text = fvm_detail::string(start, static_cast<size_t>(at_ - start));
            }
        }
        return add(node);
    }

    /* EN: Parse groups, negation, or a scalar comparison.
     * RU: Разобрать группу, отрицание или сравнение скаляров. */
    unsigned predicate(unsigned depth)
    {
        if (depth == MaxDepth)
        {
            throw FVM_INVALID_ARGUMENT;
        }
        if (take("("))
        {
            const unsigned expr = disjunction(depth + 1);
            if (!take(")"))
            {
                throw FVM_INVALID_ARGUMENT;
            }
            return expr;
        }
        if (take("!"))
        {
            return operation(FVM_TEST_NOT, predicate(depth + 1), 0);
        }
        const unsigned lhs = operand();
        static const char *const tokens[] = {"==", "!=", "<=", ">=", "<", ">"};
        static const FVM_DebugTestOp ops[] = {
            FVM_TEST_EQ, FVM_TEST_NE, FVM_TEST_LE, FVM_TEST_GE, FVM_TEST_LT, FVM_TEST_GT
        };
        for (size_t i = 0; i < sizeof(tokens) / sizeof(*tokens); ++i)
        {
            if (take(tokens[i]))
            {
                return operation(ops[i], lhs, operand());
            }
        }
        return lhs;
    }

    /* EN: Join predicates with the higher precedence logical conjunction.
     * RU: Соединить предикаты логическим И с более высоким приоритетом. */
    unsigned conjunction(unsigned depth)
    {
        unsigned lhs = predicate(depth);
        while (take("&&"))
        {
            lhs = operation(FVM_TEST_AND, lhs, predicate(depth));
        }
        return lhs;
    }

    /* EN: Join complete conjunctions with logical OR.
     * RU: Соединить готовые выражения И логическим ИЛИ. */
    unsigned disjunction(unsigned depth)
    {
        unsigned lhs = conjunction(depth);
        while (take("||"))
        {
            lhs = operation(FVM_TEST_OR, lhs, conjunction(depth));
        }
        return lhs;
    }

public:

    /* EN: Parse one entire borrowed input. No unresolved suffix is admitted.
     * RU: Разобрать весь вход. Лишний суффикс приводит к отказу. */
    Parser(const char *text, size_t size, FVM_DebugCondition &condition)
        : at_(text), end_(text + size), condition_(condition)
    {
        disjunction(0);
        spaces();
        if (at_ != end_)
        {
            throw FVM_INVALID_ARGUMENT;
        }
    }
};
} // namespace


/* EN/RU: See debug_condition.hpp. / См. debug_condition.hpp. */
FVM_Result fvm_debug_compile_condition(const char *text, size_t size, FVM_DebugCondition &condition)
{
    if (!text || !size || size > FVM_DEBUG_CONDITION_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < size; ++i)
    {
        if ((static_cast<unsigned char>(text[i]) < 32 && text[i] != '\t') || text[i] == 127)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    try
    {
        Parser parser(text, size, condition);
        condition.text = fvm_detail::string(text, size);
        return FVM_OK;
    }
    catch (FVM_Result status)
    {
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
