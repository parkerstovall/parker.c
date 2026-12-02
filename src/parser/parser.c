#include <curl/curl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "parser-structs.h"
#include "parser-utils.h"
#include "../stack/stack.h"
#include "../arena/arena.h"

static const char *ignoreTags[] = {"style", "script"};
static const char *voidTags[] = {"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "param", "source", "track", "wbr"};

static const size_t ignoreTagCount = sizeof(ignoreTags) / sizeof(ignoreTags[0]);
static const size_t voidTagCount = sizeof(voidTags) / sizeof(voidTags[0]);

static bool isNotIgnoredTag(char *tagName, size_t length)
{
    if (tagName == NULL)
    {
        return true;
    }

    char copy[length];
    for (size_t i = 0; i < length; i++)
    {
        copy[i] = tagName[i];
    }

    copy[length] = '\0';

    for (size_t i = 0; i < ignoreTagCount; i++)
    {
        if (strcasecmp(ignoreTags[i], copy) == 0)
        {
            return false;
        }
    }

    return true;
}

static bool tagNameNeedsClosingTag(const char *tagName)
{
    if (tagName == NULL)
    {
        return true;
    }

    for (size_t i = 0; i < voidTagCount; i++)
    {
        if (strcasecmp(voidTags[i], tagName) == 0)
        {
            return false;
        }
    }

    return true;
}

int parseNextChar(ParseState *parseState, char c)
{
    if (parseState->inIgnoredTag)
    {
        if (c == '<')
        {
            parseState->inTag = true;
            return 0;
        }
        else if (parseState->inTag)
        {
            if (c == ' ' || c == '>')
            {
                HtmlTag *ignoredTag = peekStack(parseState->htmlTags);
                parseState->currentItem[parseState->currentIndex] = '\0';
                if (strcasecmp(ignoredTag->tagName, parseState->currentItem) == 0)
                {
                    parseState->inIgnoredTag = false;
                    popStack(parseState->htmlTags, true);

                    HtmlTag *currentTag = peekStack(parseState->htmlTags);
                    currentTag->tagCount--;
                    currentTag->children[currentTag->tagCount] = NULL;
                }

                parseState->inTag = false;
                parseState->currentIndex = 0;
                parseState->currentItem[0] = '\0';
            }
            else if (c != '/' || parseState->lastChar != '<')
            {
                appendCharToItem(parseState, c);
            }
        }
    }
    else if (c == '<')
    {
        if (parseState->currentIndex > 0)
        {
            int err = handleTextNode(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }

            parseState->currentIndex = 0;
            parseState->currentItem[0] = '\0';
        }

        parseState->inTag = true;
        parseState->lastChar = c;
        return 0;
    }
    else if (parseState->tagAdded && c == '=' && !parseState->attributeNameAdded)
    {
        int err = handleNewAttribute(parseState);
        if (err != 0)
        {
            exit(EXIT_FAILURE);
        }

        parseState->currentIndex = 0;
        parseState->currentItem[0] = '\0';
    }
    else if (parseState->attributeNameAdded)
    {
        if (parseState->attributeValueMark == '\0' && (c == '"' || c == '\''))
        {
            parseState->attributeValueMark = c;
        }
        else if (c != parseState->attributeValueMark)
        {
            int err = appendCharToItem(parseState, c);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }
        }
        else if (parseState->currentIndex > 0)
        {
            int err = handleAttributeValue(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }
        }
        else if (parseState->lastChar == parseState->attributeValueMark)
        {
            // Empty Value, doesn't get added, carry on
            parseState->attributeNameAdded = false;
        }
    }
    else if ((parseState->inTag && (c == ' ' || c == '\n')))
    {
        if (parseState->currentIndex <= 0)
        {
            parseState->lastChar = c;
            return 0;
        }

        if (parseState->attributeNameAdded)
        {
            int err = handleAttributeValue(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }
        }
        else if (!parseState->tagAdded)
        {
            int tagLength = parseState->currentIndex;
            int err = handleNewTag(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }

            HtmlTag *newTag = peekStack(parseState->htmlTags);
            if (!isNotIgnoredTag(newTag->tagName, tagLength))
            {
                parseState->inIgnoredTag = true;
                parseState->inTag = false;
                parseState->currentIndex = 0;
                parseState->currentItem[0] = '\0';
            }
            else
            {
                parseState->tagAdded = true;
            }
        }
        else
        {
            int err = handleNewAttribute(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }

            // This branch is hit by a lone attribute with no value
            parseState->attributeNameAdded = false;
        }
    }
    else if (parseState->inTag && c == '>')
    {
        if (!parseState->tagAdded)
        {
            HtmlTag *currentTag = peekStack(parseState->htmlTags);
            if (!tagNameNeedsClosingTag(currentTag->tagName))
            {
                popStack(parseState->htmlTags, true);
            }

            int tagLength = parseState->currentIndex;
            int err = handleNewTag(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }

            HtmlTag *newTag = peekStack(parseState->htmlTags);
            if (!isNotIgnoredTag(newTag->tagName, tagLength))
            {
                parseState->inIgnoredTag = true;
                parseState->inTag = false;
                parseState->tagAdded = false;
                parseState->currentIndex = 0;
                parseState->currentItem[0] = '\0';
            }
        }
        else if (parseState->currentIndex > 0)
        {
            int err = handleNewAttribute(parseState);
            if (err != 0)
            {
                exit(EXIT_FAILURE);
            }
        }

        HtmlTag *currentTag = peekStack(parseState->htmlTags);
        if (!tagNameNeedsClosingTag(currentTag->tagName))
        {
            popStack(parseState->htmlTags, true);
        }

        parseState->inTag = false;
        parseState->tagAdded = false;
        parseState->attributeNameAdded = false;
        parseState->attributeValueMark = false;
        parseState->currentIndex = 0;
        parseState->currentItem[0] = '\0';
    }
    // Skip closing tags
    else if (parseState->inTag && (c == '/' || c == '!'))
    {
        if (parseState->lastChar == '<')
        {
            parseState->inTag = false;
            parseState->tagAdded = false;
            if (parseState->htmlTags->size > 1) // This guard ignores '<!doctype>' headers
            {
                popStack(parseState->htmlTags, true);
            }
        }
    }
    else
    {
        // After closing tag
        if (c == '>')
        {
            parseState->inTag = false;
            parseState->currentIndex = 0;
            parseState->currentItem[0] = '\0';
            parseState->nonWhiteSpaceInTextContent = false;
            return 0;
        }

        int err = appendCharToItem(parseState, c);
        if (err != 0)
        {
            exit(EXIT_FAILURE);
        }
    }

    return 0;
}

size_t parseResponse(char *contents, size_t size, size_t nmemb, void *userp)
{
    ParseState *parseState = (ParseState *)userp;

    size_t realsize = size * nmemb;

    for (size_t i = 0; i < realsize; i++)
    {
        char c = contents[i];
        int ret = parseNextChar(parseState, c);
        if (ret > 0)
        {
            exit(EXIT_FAILURE);
        }

        parseState->lastChar = c;
    }

    return realsize;
}

ParseState *newParseState()
{
    ParseState *parseState = malloc(sizeof(ParseState));
    if (!parseState)
    {
        printf("Error Code: %d\n", errno);
        perror("parseState");
        exit(EXIT_FAILURE);
    }

    parseState->arena = newArena(sizeof(HtmlTag) * 100);
    HtmlTag *rootTag = getPointer(parseState, sizeof(HtmlTag) + sizeof("ROOT"));
    rootTag->children = NULL;
    rootTag->attributeCount = 0;
    rootTag->tagCount = 0;
    rootTag->tagName = "ROOT";
    parseState->htmlTags = newStack(10, 10);
    pushStack(parseState->htmlTags, rootTag);

    parseState->inTag = false;
    parseState->tagAdded = false;
    parseState->attributeNameAdded = false;
    parseState->nonWhiteSpaceInTextContent = false;
    parseState->inIgnoredTag = false;
    parseState->maxSize = 100 * sizeof(parseState->currentItem);
    parseState->currentIndex = 0;
    parseState->lastChar = '\0';
    parseState->attributeValueMark = '\0';
    parseState->currentItem = getPointer(parseState, parseState->maxSize);
    return parseState;
}

HtmlDoc *parseHtml(char *url)
{
    CURL *curl;

    ParseState *parseState = newParseState();
    if (parseState == NULL)
    {
        exit(EXIT_FAILURE);
    }

    if (!parseState->currentItem)
    {
        printf("Error Code: %d\n", errno);
        perror("current_item");
        freeParseState(parseState, true);
        exit(EXIT_FAILURE);
    }

    /* init the curl session */
    curl = curl_easy_init();
    if (!curl)
    {
        freeParseState(parseState, true);
        exit(EXIT_FAILURE);
    }

    /* specify URL to get */
    curl_easy_setopt(curl, CURLOPT_URL, url);

    /* send all data to this function */
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, parseResponse);

    /* pass custom param to function */
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, parseState);

    /* some servers do not like requests that are made without a user-agent
       field, so we provide one */
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "libcurl-agent/1.0");

    /* get it! */
    CURLcode result = curl_easy_perform(curl);

    /* cleanup curl stuff */
    curl_easy_cleanup(curl);

    /* check for errors */
    if (result != CURLE_OK)
    {
        fprintf(stderr, "curl_easy_perform() failed: %s\n",
                curl_easy_strerror(result));

        freeParseState(parseState, true);
        exit(EXIT_FAILURE);
    }

    HtmlTag *htmlTag = popStack(parseState->htmlTags, false);
    freeParseState(parseState, false);

    HtmlDoc *doc = getPointer(parseState, sizeof(HtmlDoc));
    doc->arena = parseState->arena;
    doc->rootTag = htmlTag;
    return doc;
}