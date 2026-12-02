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

// Example Call
int main(int argc, char *argv[])
{
    // Setup CURL (We dont do the global CURL stuff inside the parse method in case we want to parse multuple pages)
    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if (result != CURLE_OK)
    {
        return -1;
    }

    // This returns a parse state only for the purpose of freeing it after you're done with it
    ParseState *parseState = parseHtml("https://parkerstovall.com");

    // Grab the first tag (Its a ROOT tag that hold all the HTML)
    HtmlTag *tag = popStack(parseState->htmlTags, false);

    // Print them with above helper method
    printTags(tag, 0);

    // Exposed helper to free the parse state after you're done with ut
    freeParseState(parseState, true);

    // Need to call this after everything
    curl_global_cleanup();
}
