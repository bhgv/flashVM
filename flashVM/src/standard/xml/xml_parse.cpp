/* Copyright (c) 2026 bhgv
 * EN: Parse counted UTF-8 XML into detached AVM1 nodes before replacing a document.
 * RU: Разбор XML в UTF-8 в отдельные узлы AVM1 перед заменой документа.
 */
#include "xml_internal.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/execution.h"
#include <cstring>

namespace fvm_xml
{
namespace
{


/* EN: Recognize XML whitespace in byte-oriented syntax. / RU: Распознать XML-пробел в байтовом синтаксисе. */
bool whitespace(char ch)
{
    return ch == ' ' || ch == '\r' || ch == '\n' || ch == '\t';
}


/* EN: Recognize name bytes in already validated UTF-8. / RU: Распознать байты имени в проверенном UTF-8. */
bool name_byte(char ch, bool initial)
{
    return (unsigned char)ch >= 128 || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == ':' ||
        ch == '_' || (!initial && ((ch >= '0' && ch <= '9') || ch == '-' || ch == '.'));
}


/* [GC:] EN: Own parser progress and a stack of unpublished parent identities.
 * RU: Хранить позицию разбора и стек неопубликованных родительских узлов. */
class Parser
{
    FVM_Context *context_;              /* Owning context for strings and nodes. */
    FVM_Object *prototype_;             /* Borrowed constructor prototype for parsed children. */
    const char *input_;                  /* Borrowed counted UTF-8 bytes from the rooted argument. */
    size_t size_;                       /* Total accessible input bytes. */
    size_t at_;                         /* Current byte offset. */
    size_t nodes_;                      /* Number of allocated document children. */
    bool ignore_white_;                 /* Skip whitespace-only text nodes. */
    const FVM_XmlSettings *e4x_;         /* Borrowed E4X settings, absent for legacy XML. */
    fvm_detail::vector<FVM_Object *> owners_; /* [GC:] Parser stack retained by the native-call barrier. */
    FVM_ExecutionWorkScope work_;        /* Shared AVM1 instruction/work budget. */


    /* EN: Check a token at the current position. / RU: Сверить токен в текущей позиции. */
    bool starts(const char *token)
    {
        const size_t count = std::strlen(token);
        return count <= size_ - at_ && !std::memcmp(input_ + at_, token, count);
    }


    /* EN: Move past XML whitespace. / RU: Пропустить пробельные символы XML. */
    void spaces()
    {
        while (at_ < size_ && whitespace(input_[at_]))
        {
            ++at_;
        }
    }


    /* EN: Copy the next qualified name. / RU: Скопировать следующее квалифицированное имя. */
    bool name(fvm_detail::string &out)
    {
        const size_t start = at_;
        if (at_ == size_ || !name_byte(input_[at_], true))
        {
            return false;
        }
        ++at_;
        while (at_ < size_ && name_byte(input_[at_], false))
        {
            ++at_;
        }
        out = fvm_detail::string(input_ + start, at_ - start);
        return true;
    }


    /* EN: Record a Flash XML parse error without raising an AVM1 exception.
     * RU: Записать ошибку XML в формате Flash без исключения AVM1. */
    FVM_Result malformed(int code)
    {
        status = code;
        return FVM_OK;
    }


    /* [GC:] EN: Create one token's node and append it to the current parent.
     * RU: Создать узел из токена и добавить к текущему родителю. */
    FVM_Result attach(unsigned int type, const FVM_Value &text, FVM_Object **out)
    {
        if (++nodes_ > FVM_XML_MAX_NODES)
        {
            return malformed(FVM_XML_STATUS_RESOURCE);
        }
        FVM_Result result = make_node(context_, prototype_, prototype_, type, text, out);
        if (result == FVM_OK)
        {
            FVM_Object *parent = owners_.back();
            result = append_new(parent, state(context_, parent), *out, state(context_, *out));
        }
        return result;
    }


    /* [GC:] EN: Decode the text range and apply whitespace rules for XML or E4X.
     * RU: Декодировать текстовый диапазон и применить правила пробелов XML или E4X. */
    FVM_Result text(size_t start, size_t end)
    {
        fvm_detail::vector<char> decoded;
        const FVM_Result result = unescape(input_ + start, end - start, decoded);
        if (result != FVM_OK)
        {
            return result;
        }
        const char *bytes = decoded.empty() ? "" : decoded.begin();
        size_t count = decoded.size();
        size_t first_nonspace = 0;
        while (first_nonspace < count && whitespace(bytes[first_nonspace]))
        {
            ++first_nonspace;
        }
        if (!count || (ignore_white_ && first_nonspace == count))
        {
            return FVM_OK;
        }
        if (e4x_ && ignore_white_)
        {
            while (count > first_nonspace && whitespace(bytes[count - 1]))
            {
                --count;
            }
            bytes += first_nonspace;
            count -= first_nonspace;
        }
        FVM_Value value;
        fvm_value_string_bytes(&value, bytes, count);
        FVM_Object *node = 0;
        return attach(FVM_XML_TEXT, value, &node);
    }


    /* [GC:] EN: Retain the counted CDATA payload, including empty and blank sections.
     * RU: Сохранить содержимое CDATA, включая пустые и пробельные секции. */
    FVM_Result cdata(size_t start, size_t end)
    {
        FVM_Value value;
        fvm_value_string_bytes(&value, input_ + start, end - start);
        FVM_Object *node = 0;
        const FVM_Result result = attach(FVM_XML_TEXT, value, &node);
        if (result == FVM_OK && node && e4x_)
        {
            fvm_value_boolean(&state(context_, node)->properties[FVM_XML_CDATA_MARK], true);
        }
        return result;
    }


    /* [GC:] EN: Retain an E4X comment or processing instruction from a bounded token.
     * RU: Сохранить комментарий или инструкцию E4X из токена с известными границами. */
    FVM_Result auxiliary(size_t start, size_t end, unsigned int type)
    {
        size_t body = end;
        size_t target = start;
        if (type == FVM_XML_INSTRUCTION)
        {
            while (target < end && whitespace(input_[target]))
            {
                ++target;
            }
            body = target;
            if (body == end || !name_byte(input_[body++], true))
            {
                return malformed(FVM_XML_STATUS_ELEMENT);
            }
            while (body < end && name_byte(input_[body], false))
            {
                ++body;
            }
            if (body < end && !whitespace(input_[body]))
            {
                return malformed(FVM_XML_STATUS_ELEMENT);
            }
        }
        FVM_Value label;
        fvm_value_string_bytes(&label, input_ + target, body - target);
        FVM_Object *node = 0;
        FVM_Result result = attach(type, label, &node);
        if (result == FVM_OK && node && type == FVM_XML_INSTRUCTION)
        {
            FVM_Object *data = state(context_, node);
            if (start != target)
            {
                result = store_text(context_, data, FVM_XML_INSTRUCTION_HEAD, input_ + start, target - start);
            }
            while (body < end && whitespace(input_[body]))
            {
                ++body;
            }
            if (result == FVM_OK)
            {
                result = store_text(context_, data, FVM_XML_INSTRUCTION_DATA, input_ + body, end - body);
            }
        }
        return result;
    }


    /* EN: Consume the first matching terminator for comments, PI or CDATA.
     * RU: Прочитать до первого завершителя комментария, инструкции или CDATA. */
    FVM_Result delimited(size_t prefix, const char *end_token, int error, const char *save, unsigned int type)
    {
        const size_t original = at_;
        at_ += prefix;
        const size_t start = at_;
        while (at_ < size_ && !starts(end_token))
        {
            ++at_;
        }
        if (at_ == size_)
        {
            return malformed(error);
        }
        const size_t end = at_;
        at_ += std::strlen(end_token);
        if (save)
        {
            return store_text(context_, owners_.front(), save, input_ + original, at_ - original);
        }
        if (type == FVM_XML_TEXT)
        {
            return cdata(start, end);
        }
        return type != FVM_XML_DOCUMENT ? auxiliary(start, end, type) : FVM_OK;
    }


    /* EN: Retain the document type as syntax, without resolving or expanding declarations.
     * RU: Сохранить строку типа документа без разрешения и раскрытия объявлений. */
    FVM_Result doctype()
    {
        const size_t start = at_;
        size_t group = 0;
        char quote = 0;
        for (; at_ < size_; ++at_)
        {
            const char ch = input_[at_];
            if (quote)
            {
                if (ch == quote)
                {
                    quote = 0;
                }
            }
            else if (ch == '\'' || ch == '"')
            {
                quote = ch;
            }
            else if (ch == '[')
            {
                ++group;
            }
            else if (ch == ']' && group)
            {
                --group;
            }
            else if (ch == '>' && !group)
            {
                ++at_;
                return store_text(context_, owners_.front(), "docTypeDecl", input_ + start, at_ - start);
            }
        }
        return malformed(FVM_XML_STATUS_DOCTYPE);
    }


    /* [GC:] EN: Copy a quoted attribute to the element's attributes object.
     * RU: Скопировать атрибут в кавычках в объект атрибутов элемента. */
    FVM_Result attribute(FVM_Object *attributes)
    {
        fvm_detail::string key;
        if (!name(key))
        {
            return malformed(FVM_XML_STATUS_ELEMENT);
        }
        spaces();
        if (at_ == size_ || input_[at_++] != '=')
        {
            return malformed(FVM_XML_STATUS_ELEMENT);
        }
        spaces();
        if (at_ == size_ || (input_[at_] != '\'' && input_[at_] != '"'))
        {
            return malformed(FVM_XML_STATUS_ATTRIBUTE);
        }
        const char quote = input_[at_++];
        const size_t start = at_;
        while (at_ < size_ && input_[at_] != quote && input_[at_] != '<')
        {
            ++at_;
        }
        if (at_ == size_ || input_[at_] != quote)
        {
            return malformed(FVM_XML_STATUS_ATTRIBUTE);
        }
        fvm_detail::vector<char> bytes;
        const FVM_Result result = unescape(input_ + start, at_ - start, bytes);
        ++at_;
        return result == FVM_OK ?
            store_text(context_, attributes, key, bytes.empty() ? "" : bytes.begin(), bytes.size()) : result;
    }


    /* [GC:] EN: Parse one start tag and push the scope unless it is self-closing.
     * RU: Разобрать открывающий тег и добавить его в стек, если он не закрывается сразу. */
    FVM_Result open()
    {
        ++at_;
        fvm_detail::string key;
        if (!name(key))
        {
            return malformed(FVM_XML_STATUS_ELEMENT);
        }
        FVM_Value text_value;
        fvm_value_string_bytes(&text_value, key.c_str(), key.size());
        FVM_Object *element = 0;
        FVM_Result result = attach(FVM_XML_ELEMENT, text_value, &element);
        if (result != FVM_OK || status)
        {
            return result;
        }
        FVM_Object *attributes = edge(element, "attributes");
        while (at_ < size_)
        {
            spaces();
            if (starts("/>"))
            {
                at_ += 2;
                return FVM_OK;
            }
            if (starts(">"))
            {
                ++at_;
                if (owners_.size() >= FVM_XML_MAX_DEPTH)
                {
                    return malformed(FVM_XML_STATUS_RESOURCE);
                }
                owners_.push_back(element);
                return FVM_OK;
            }
            result = work_.step();
            if (result == FVM_OK)
            {
                result = attribute(attributes);
            }
            if (result != FVM_OK || status)
            {
                return result;
            }
        }
        return malformed(FVM_XML_STATUS_ELEMENT);
    }


    /* EN: Match the top opening name and close its scope.
     * RU: Сопоставить закрывающий тег с последним открывающим и снять его со стека. */
    FVM_Result close()
    {
        at_ += 2;
        fvm_detail::string key;
        if (!name(key))
        {
            return malformed(FVM_XML_STATUS_ELEMENT);
        }
        spaces();
        if (at_ == size_ || input_[at_++] != '>')
        {
            return malformed(FVM_XML_STATUS_ELEMENT);
        }
        if (owners_.size() == 1)
        {
            return malformed(FVM_XML_STATUS_CLOSE);
        }
        const FVM_Value open_key = label(state(context_, owners_.back()));
        if (key.size() != fvm_string_size(open_key) || std::memcmp(key.c_str(), open_key.string, key.size()))
        {
            return malformed(FVM_XML_STATUS_UNCLOSED);
        }
        owners_.pop_back();
        return FVM_OK;
    }


    /* [GC:] EN: Parse one XML token or text run. / RU: Разобрать один токен XML или текстовый фрагмент. */
    FVM_Result token()
    {
        if (starts("<!--"))
        {
            return delimited(4, "-->", FVM_XML_STATUS_COMMENT, 0,
                e4x_ && !e4x_->ignore_comments ? FVM_XML_COMMENT : FVM_XML_DOCUMENT);
        }
        if (starts("<![CDATA["))
        {
            return delimited(9, "]]>", FVM_XML_STATUS_CDATA, 0, FVM_XML_TEXT);
        }
        if (starts("<!DOCTYPE"))
        {
            return doctype();
        }
        if (starts("<?"))
        {
            const bool declaration = starts("<?xml ") || starts("<?xml\n") || starts("<?xml\t") || starts("<?xml\r");
            return delimited(2, "?>", FVM_XML_STATUS_PROLOG, declaration ? "xmlDecl" : 0,
                e4x_ && !e4x_->ignore_instructions ? FVM_XML_INSTRUCTION : FVM_XML_DOCUMENT);
        }
        if (starts("</"))
        {
            return close();
        }
        if (starts("<"))
        {
            return open();
        }
        const size_t start = at_;
        while (at_ < size_ && input_[at_] != '<')
        {
            ++at_;
        }
        return text(start, at_);
    }

  public:
    int status; /* Flash XML parse status, independent of VM execution failures. */


    /* [GC:] EN: Borrow one source string and its retained node prototype during parsing.
     * RU: Заимствовать строку и удерживаемый прототип узлов до конца разбора. */
    Parser(FVM_Context *context, FVM_Object *prototype, const FVM_Value &input, bool ignore_white, const FVM_XmlSettings *e4x)
        : context_(context), prototype_(prototype), input_(input.string), size_(fvm_string_size(input)), at_(0),
          nodes_(0), ignore_white_(ignore_white), e4x_(e4x), work_(context), status(0)
    {
    }


    /* [GC:] EN: Fill the staging document and keep the parsed prefix on syntax errors.
     * RU: Заполнить временный документ и сохранить прочитанный префикс при синтаксической ошибке. */
    FVM_Result run(FVM_Object *document)
    {
        if (size_ > FVM_XML_MAX_BYTES)
        {
            return malformed(FVM_XML_STATUS_RESOURCE);
        }
        if (fvm_utf8_validate(input_, size_, 0) != FVM_UTF8_OK || std::memchr(input_, 0, size_))
        {
            return malformed(FVM_XML_STATUS_ELEMENT);
        }
        if (starts("\xef\xbb\xbf"))
        {
            at_ += 3;
        }
        owners_.push_back(document);
        while (at_ < size_ && !status)
        {
            FVM_Result result = work_.step();
            if (result == FVM_OK)
            {
                result = token();
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return !status && owners_.size() != 1 ? malformed(FVM_XML_STATUS_UNCLOSED) : FVM_OK;
    }
};
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result parse_into(FVM_Context *context, FVM_Object *document, FVM_Object *node_prototype,
    const FVM_Value &input, bool ignore_white, int &status, const FVM_XmlSettings *e4x)
{
    Parser parser(context, node_prototype, input, ignore_white, e4x);
    const FVM_Result result = parser.run(document);
    status = parser.status;
    return result;
}
}
