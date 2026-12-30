#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>

#define MAX 100

typedef enum
{
    P_STATE_IDLE,
    P_STATE_SINGLELINE_COMMENT,
    P_STATE_MULTILINE_COMMENT,
    P_STATE_PREPROCESSOR,
    P_STATE_STRING,
    P_STATE_CHARACTER,
    P_STATE_WORD
} Parser_State;

typedef enum
{
    P_EVENT_NONE,
    P_EVENT_SINGLELINE_COMMENT,
    P_EVENT_MULTILINE_COMMENT,
    P_EVENT_PREPROCESSOR,
    P_EVENT_HEADER,
    P_EVENT_WHITESPACE,
    P_EVENT_STRING,
    P_EVENT_CHARACTER,
    P_EVENT_KEYWORD,
    P_EVENT_IDENTIFIER,
    P_EVENT_NUMBER,
    P_EVENT_OPERATOR,
    P_EVENT_SPECIAL_CHARACTER,
    P_EVENT_EOF
} Parser_Event_Type;

typedef struct
{
    Parser_Event_Type type;
    char data[MAX];
    int length;
} Parser_Event;

Parser_Event *get_parser_event(FILE *fptr);

#endif