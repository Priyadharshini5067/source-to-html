#ifndef HTML_H
#define HTML_H

#include <stdio.h>
#include "parser.h"

void html_begin(FILE *fptr);
void html_end(FILE *fptr);
void source_to_html(FILE *fptr, Parser_Event *event);

#endif