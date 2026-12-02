#include "parser/parser.h"
#include "parser/parser-utils.h"
#include "parser/parser-structs.h"
#include "arena/arena.h"
#include <time.h>
#include <stdio.h>

static void printTags(HtmlTag *tag, int depth)
{
    for (int i = 0; i < depth; i++)
    {
        printf(" ");
    }

    printf("<%s", tag->tagName);
    for (int i = 0; i < tag->attributeCount; i++)
    {
        printf(" %s", tag->attributes[i]->attributeName);

        if (tag->attributes[i]->attributeValue)
        {
            printf("=\"%s\"", tag->attributes[i]->attributeValue);
        }
    }

    printf(">\n");

    for (int i = 0; i < tag->tagCount; i++)
    {
        printTags(tag->children[i], depth + 1);
    }

    for (int i = 0; i < depth; i++)
    {
        printf(" ");
    }

    printf("</%s>\n", tag->tagName);
}

static char *html = "<html></html>";

int main(int argc, char *argv[])
{
    char *file_name = "/home/parker/repos/parker.c/src/file.html";
    FILE *fptr = fopen(file_name, "r");
    if (fptr == NULL)
    {
        printf("Error: Failed to open file '%s'.\n", file_name);
        return 1;
    }

    char *myString = malloc(sizeof(char) * 2500);
    if (!myString)
    {
        printf("Error Code: %d\n", errno);
        perror("*myString");
        exit(EXIT_FAILURE);
    }

    ParseState *parseState = newParseState();
    while (fgets(myString, 2500, fptr))
    {
        parseResponse(myString, strlen(myString), 1, parseState);
    }

    HtmlTag *htmlTag = popStack(parseState->htmlTags, false);
    printTags(htmlTag, 0);

    freeParseState(parseState, true);

    fclose(fptr);
    //  CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    //  if (result != CURLE_OK)
    //  {
    //      return -1;
    //  }

    // printTags(htmlTag, 0);

    // freeHtmlTag(htmlTag);

    // /* we are done with libcurl, so clean it up */
    // curl_global_cleanup();
}
