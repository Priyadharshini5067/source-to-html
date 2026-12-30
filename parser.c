#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "parser.h"

static Parser_Event event;
static Parser_State state = P_STATE_IDLE;

static int line_start = 1;
static int expect_header = 0;

/* Store the parsed token in the event structure */
static Parser_Event *set_parser_event(Parser_Event_Type type,
                                      char data[], int length)
{
    if (length >= MAX)
    {
        length = MAX - 1;
    }

    event.type = type;
    event.length = length;

    memcpy(event.data, data, length);

    event.data[length] = '\0';

    return &event;
}

/* Append a character without exceeding buffer size */
static void appendCharacter(char data[], int *length, int ch)
{
    if (*length < MAX - 1)
    {
        data[*length] = (char)ch;
        (*length)++;
    }
}

/* Return an unused character to the input stream */
static void returnCharacter(FILE *file, int ch)
{
    if (ch != EOF)
    {
        ungetc(ch, file);
    }
}

/* Check whether a character belongs to an identifier */
static int isTokenCharacter(int ch)
{
    return isalnum((unsigned char)ch) || ch == '_';
}

/* Check whether the token is a C keyword */
int is_keyword(char token[])
{
    static const char *const keywords[] =
    {
        "auto", "break", "case", "char", "const",
        "continue", "default", "do", "double", "else",
        "enum", "extern", "float", "for", "goto",
        "if", "int", "long", "register", "return",
        "short", "signed", "sizeof", "static", "struct",
        "switch", "typedef", "union", "unsigned", "void",
        "volatile", "while"
    };

    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t index = 0; index < count; index++)
    {
        if (!strcmp(keywords[index], token))
        {
            return 1;
        }
    }

    return 0;
}

/* Validate hexadecimal numbers */
static int isHexadecimal(const char *text)
{
    if (*text == '\0')
    {
        return 0;
    }

    for (; *text != '\0'; text++)
    {
        if (!isxdigit((unsigned char)*text))
        {
            return 0;
        }
    }

    return 1;
}

/* Check whether the token is a number */
int is_number(char token[])
{
    if (token[0] == '0' &&
        (token[1] == 'x' || token[1] == 'X'))
    {
        return isHexadecimal(token + 2);
    }

    if (token[0] == '\0')
    {
        return 0;
    }

    int decimalFound = 0;

    for (const char *ptr = token; *ptr; ptr++)
    {
        if (*ptr == '.')
        {
            if (decimalFound)
            {
                return 0;
            }

            decimalFound = 1;
        }
        else if (!isdigit((unsigned char)*ptr))
        {
            return 0;
        }
    }

    return 1;
}

/* Read a preprocessor directive */
static Parser_Event *readPreprocessor(FILE *file)
{
    char data[MAX];
    int length = 0;
    int ch;

    appendCharacter(data, &length, '#');

    while ((ch = fgetc(file)) != EOF)
    {
        if (!isalpha((unsigned char)ch) && ch != '_')
        {
            break;
        }

        appendCharacter(data, &length, ch);
    }

    returnCharacter(file, ch);

    data[length] = '\0';

    expect_header = !strcmp(data, "#include");

    line_start = 0;

    return set_parser_event(P_EVENT_PREPROCESSOR,
                            data, length);
}

/* Process whitespace characters */
static Parser_Event *readWhitespace(int ch)
{
    char data[2] = {(char)ch, '\0'};

    if (ch == '\n')
    {
        line_start = 1;
        expect_header = 0;
    }

    return set_parser_event(P_EVENT_WHITESPACE,
                            data, 1);
}

/* Read an included header filename */
static Parser_Event *readHeader(FILE *file, int opening)
{
    char data[MAX];

    int length = 0;
    int ch;

    int closing = (opening == '<') ? '>' : '"';

    appendCharacter(data, &length, opening);

    while ((ch = fgetc(file)) != EOF)
    {
        appendCharacter(data, &length, ch);

        if (ch == closing)
        {
            break;
        }
    }

    expect_header = 0;
    line_start = 0;

    return set_parser_event(P_EVENT_HEADER,
                            data, length);
}

/* Read single-line and multiline comments */
static Parser_Event *readComment(FILE *file, int marker)
{
    char data[MAX];

    int length = 0;
    int ch;

    Parser_Event_Type type;

    appendCharacter(data, &length, '/');
    appendCharacter(data, &length, marker);

    if (marker == '/')
    {
        state = P_STATE_SINGLELINE_COMMENT;
        type = P_EVENT_SINGLELINE_COMMENT;

        while ((ch = fgetc(file)) != EOF)
        {
            if (ch == '\n')
            {
                returnCharacter(file, ch);
                break;
            }

            appendCharacter(data, &length, ch);
        }
    }
    else
    {
        state = P_STATE_MULTILINE_COMMENT;
        type = P_EVENT_MULTILINE_COMMENT;

        int previous = 0;

        while ((ch = fgetc(file)) != EOF)
        {
            appendCharacter(data, &length, ch);

            if (previous == '*' && ch == '/')
            {
                break;
            }

            previous = ch;
        }
    }

    state = P_STATE_IDLE;

    return set_parser_event(type, data, length);
}

/* Process division operators and comments */
static Parser_Event *readSlash(FILE *file)
{
    int next = fgetc(file);

    if (next == '/' || next == '*')
    {
        return readComment(file, next);
    }

    char data[3] = {'/', '\0', '\0'};

    if (next == '=')
    {
        data[1] = '=';

        return set_parser_event(P_EVENT_OPERATOR,
                                data, 2);
    }

    returnCharacter(file, next);

    return set_parser_event(P_EVENT_OPERATOR,
                            data, 1);
}

/* Read string and character literals */
static Parser_Event *readLiteral(FILE *file, int quote)
{
    char data[MAX];

    int length = 0;
    int ch;
    int escaped = 0;

    Parser_Event_Type type;

    if (quote == '"')
    {
        state = P_STATE_STRING;
        type = P_EVENT_STRING;
    }
    else
    {
        state = P_STATE_CHARACTER;
        type = P_EVENT_CHARACTER;
    }

    appendCharacter(data, &length, quote);

    while ((ch = fgetc(file)) != EOF)
    {
        appendCharacter(data, &length, ch);

        if (escaped)
        {
            escaped = 0;
            continue;
        }

        if (ch == '\\')
        {
            escaped = 1;
        }
        else if (ch == quote)
        {
            break;
        }
    }

    state = P_STATE_IDLE;

    return set_parser_event(type, data, length);
}

/* Read keywords, identifiers and numeric tokens */
static Parser_Event *readToken(FILE *file, int first)
{
    char data[MAX];

    int length = 0;
    int ch;

    appendCharacter(data, &length, first);

    while ((ch = fgetc(file)) != EOF &&
           isTokenCharacter(ch))
    {
        appendCharacter(data, &length, ch);
    }

    /* Handle decimal numbers */
    if (ch == '.' && isdigit((unsigned char)first))
    {
        appendCharacter(data, &length, ch);

        while ((ch = fgetc(file)) != EOF &&
               isdigit((unsigned char)ch))
        {
            appendCharacter(data, &length, ch);
        }
    }

    returnCharacter(file, ch);

    data[length] = '\0';

    Parser_Event_Type type = P_EVENT_IDENTIFIER;

    if (is_keyword(data))
    {
        type = P_EVENT_KEYWORD;
    }
    else if (is_number(data))
    {
        type = P_EVENT_NUMBER;
    }

    return set_parser_event(type, data, length);
}

/* Read single-character and two-character operators */
static Parser_Event *readOperator(FILE *file, int first)
{
    char data[3];

    int length = 0;

    appendCharacter(data, &length, first);

    int next = fgetc(file);

    int repeatedOperator =
        (next == first &&
         (first == '+' || first == '-' ||
          first == '&' || first == '|'));

    if (next == '=' || repeatedOperator)
    {
        appendCharacter(data, &length, next);
    }
    else
    {
        returnCharacter(file, next);
    }

    return set_parser_event(P_EVENT_OPERATOR,
                            data, length);
}

/* Identify and return the next parser event */
Parser_Event *get_parser_event(FILE *fptr)
{
    int ch = fgetc(fptr);

    if (ch == EOF)
    {
        return set_parser_event(P_EVENT_EOF, "", 0);
    }

    /* Identify preprocessor directives */
    if (line_start && ch == '#')
    {
        return readPreprocessor(fptr);
    }

    /* Identify whitespace */
    if (isspace((unsigned char)ch))
    {
        return readWhitespace(ch);
    }

    /* Identify included header files */
    if (expect_header && (ch == '<' || ch == '"'))
    {
        return readHeader(fptr, ch);
    }

    expect_header = 0;
    line_start = 0;

    /* Identify comments and division operators */
    if (ch == '/')
    {
        return readSlash(fptr);
    }

    /* Identify strings and character literals */
    if (ch == '"' || ch == '\'')
    {
        return readLiteral(fptr, ch);
    }

    /* Identify keywords, identifiers and numbers */
    if (isTokenCharacter(ch))
    {
        return readToken(fptr, ch);
    }

    /* Identify operators */
    if (strchr("+-*=<>%!&|", ch) != NULL)
    {
        return readOperator(fptr, ch);
    }

    /* Handle remaining special characters */
    char data[2] = {(char)ch, '\0'};

    return set_parser_event(P_EVENT_SPECIAL_CHARACTER,
                            data, 1);
}