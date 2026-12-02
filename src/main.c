#include "parser/parser.h"
#include "parser/parser-utils.h"
#include "parser/parser-structs.h"
#include "arena/arena.h"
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

int main(int argc, char *argv[])
{
    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if (result != CURLE_OK)
    {
        return -1;
    }

    HtmlDoc *doc = parseHtml("https://www.example.com");

    printTags(doc->rootTag, 0);
    freeArena(doc->arena);
    doc = NULL;

    /* we are done with libcurl, so clean it up */
    curl_global_cleanup();
}
