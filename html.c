#include <stdio.h>
#include "html.h"

/* Write the initial HTML structure */
void html_begin(FILE *fptr)
{
    const char *html_start =
        "<!DOCTYPE html>\n"
        "<html>\n"
        "<head>\n"
        "<title>Source to HTML</title>\n"
        "<link rel=\"stylesheet\" href=\"styles.css\">\n"
        "</head>\n"
        "<body>\n"
        "<pre>\n";

    fputs(html_start, fptr);
}

/* Write the closing HTML tags */
void html_end(FILE *fptr)
{
    fputs("</pre>\n"
          "</body>\n"
          "</html>\n", fptr);
}

/* Convert special characters into HTML entities */
void print_html_text(FILE *fptr, char data[])
{
    for (const char *ptr = data; *ptr != '\0'; ptr++)
    {
        if (*ptr == '<')
        {
            fputs("&lt;", fptr);
        }
        else if (*ptr == '>')
        {
            fputs("&gt;", fptr);
        }
        else if (*ptr == '&')
        {
            fputs("&amp;", fptr);
        }
        else
        {
            fputc(*ptr, fptr);
        }
    }
}

/* Identify the CSS class for each parser event */
static const char *getClassName(const Parser_Event *event)
{
    switch (event->type)
    {
        case P_EVENT_SINGLELINE_COMMENT:
        case P_EVENT_MULTILINE_COMMENT:
            return "comment";

        case P_EVENT_PREPROCESSOR:
            return "preprocessor";

        case P_EVENT_HEADER:
            return "header";

        case P_EVENT_STRING:
            return "string";

        case P_EVENT_CHARACTER:
            return "character";

        case P_EVENT_KEYWORD:
            return "keyword";

        case P_EVENT_IDENTIFIER:
            return "identifier";

        case P_EVENT_NUMBER:
            return "number";

        case P_EVENT_OPERATOR:
            return "operator";

        default:
            return NULL;
    }
}

/* Convert parser events into highlighted HTML text */
void source_to_html(FILE *fptr, Parser_Event *event)
{
    if (event->type == P_EVENT_EOF ||
        event->type == P_EVENT_NONE)
    {
        return;
    }

    if (event->type == P_EVENT_WHITESPACE ||
        event->type == P_EVENT_SPECIAL_CHARACTER)
    {
        print_html_text(fptr, event->data);
        return;
    }

    const char *cssClass = getClassName(event);

    if (cssClass == NULL)
    {
        return;
    }

    fprintf(fptr, "<span class=\"%s\">", cssClass);

    print_html_text(fptr, event->data);

    fputs("</span>", fptr);
}