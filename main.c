#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "html.h"

/* Convert source file contents into HTML */
static void convertToHTML(FILE *source, FILE *destination)
{
    Parser_Event *event;

    html_begin(destination);

    while ((event = get_parser_event(source)) != NULL)
    {
        if (event->type == P_EVENT_EOF)
        {
            break;
        }

        source_to_html(destination, event);
    }

    html_end(destination);
}

int main(int argc, char *argv[])
{
    char output_file[200];

    /* Validate command-line arguments */
    if (argc != 2)
    {
        printf("Usage: ./a.out <source_file>\n");
        return EXIT_FAILURE;
    }

    /* Open the input source file */
    FILE *input = fopen(argv[1], "r");

    if (!input)
    {
        printf("Source file opening failed\n");
        return EXIT_FAILURE;
    }

    /* Generate the output HTML filename */
    int length = snprintf(output_file,
                          sizeof(output_file),
                          "%s.html", argv[1]);

    if (length < 0 || length >= (int)sizeof(output_file))
    {
        printf("Output filename is too long\n");

        fclose(input);

        return EXIT_FAILURE;
    }

    /* Open the destination file */
    FILE *output = fopen(output_file, "w");

    if (!output)
    {
        printf("Output file opening failed\n");

        fclose(input);

        return EXIT_FAILURE;
    }

    /* Perform source code conversion */
    convertToHTML(input, output);

    /* Check for file processing errors */
    int failed = ferror(input) || ferror(output);

    fclose(input);

    if (fclose(output) == EOF)
    {
        failed = 1;
    }

    if (failed)
    {
        printf("File processing failed\n");
        return EXIT_FAILURE;
    }

    printf("HTML file generated successfully: %s\n",
           output_file);

    return EXIT_SUCCESS;
}