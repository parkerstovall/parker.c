#include "parser-structs.h"
#include "../arena/arena.h"
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>

void freeParseState(ParseState *parseState, bool freeTags)
{
    if (!parseState)
    {
        return;
    }

    if (freeTags)
    {
        freeStack(parseState->htmlTags, NULL);
    }

    freeArena(parseState->arena);
    free(parseState);
}

void *getPointer(ParseState *parseState, size_t size)
{
    ArenaAllocateResp resp = arenaAllocate(parseState->arena, size);
    parseState->arena = resp.arena;

    return resp.ptr;
}

void *getPointerRealloc(ParseState *parseState, void *oldPtr, size_t oldSize, size_t newSize)
{
    ArenaAllocateResp resp = areanReallocate(parseState->arena, oldPtr, oldSize, newSize);
    parseState->arena = resp.arena;

    return resp.ptr;
}

void copyCurrentItem(ParseState *parseState, char *ptr)
{
    int start = -1;
    int end = parseState->currentIndex;

    for (int j = 0; j < parseState->currentIndex; j++)
    {
        char c = parseState->currentItem[j];
        if (c != ' ' && c != '\n' && c != '\t' && c != '\r')
        {
            if (start == -1)
            {
                start = j;
            }

            end = j + 1;
        }
    }

    int index = 0;
    for (int j = start; j < end; j++)
    {
        ptr[index++] = parseState->currentItem[j];
    }
}

int handleTextNode(ParseState *parseState)
{
    // Dont want to add whitespace as text content
    if (!parseState->nonWhiteSpaceInTextContent)
    {
        return 0;
    }

    HtmlAttribute *textAttr = getPointer(parseState, sizeof(HtmlAttribute));
    textAttr->attributeName = "CONTENT";

    textAttr->attributeValue = getPointer(parseState, sizeof(char) * parseState->currentIndex + 1);
    if (textAttr->attributeValue == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("attributeValue");
        exit(EXIT_FAILURE);
    }

    // for (int j = 0; j < parseState->currentIndex; j++)
    // {
    //     textAttr->attributeValue[j] = parseState->currentItem[j];
    // }

    copyCurrentItem(parseState, textAttr->attributeValue);

    textAttr->attributeValue[parseState->currentIndex] = '\0';
    parseState->currentIndex = 0;
    parseState->currentItem[0] = '\0';

    HtmlTag *tag = getPointer(parseState, sizeof(HtmlTag));
    if (tag == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("htmlTags");
        exit(EXIT_FAILURE);
    }

    tag->children = NULL;
    tag->tagCount = 0;
    tag->maxSize = 0;
    tag->tagName = "TEXT";

    HtmlTag *currentTag = peekStack(parseState->htmlTags);
    if (currentTag->tagCount == 0)
    {
        currentTag->children = getPointer(parseState, sizeof(HtmlTag *));
        currentTag->maxSize = sizeof(HtmlTag *);
        if (!currentTag->children)
        {
            printf("Error Code: %d\n", errno);
            perror("currentTag->children");
            exit(EXIT_FAILURE);
        }
    }
    else
    {
        size_t newSize = sizeof(HtmlTag *) * (currentTag->tagCount + 1);
        if (newSize > currentTag->maxSize)
        {
            newSize = sizeof(HtmlTag *) * (currentTag->tagCount * 2);
            HtmlTag **tmpTags = getPointerRealloc(parseState, currentTag->children, currentTag->maxSize, newSize);
            if (!tmpTags)
            {
                printf("Error Code: %d\n", errno);
                perror("*tmpTags");
                exit(EXIT_FAILURE);
            }

            currentTag->children = tmpTags;
            currentTag->maxSize = newSize;
        }
    }

    tag->attributes = getPointer(parseState, sizeof(HtmlAttribute *));
    if (!tag->attributes)
    {
        printf("Error Code: %d\n", errno);
        perror("tag->attributes");
        exit(EXIT_FAILURE);
    }

    tag->attributes[0] = textAttr;
    tag->attributeCount = 1;

    currentTag->children[currentTag->tagCount] = tag;
    currentTag->tagCount++;
    parseState->nonWhiteSpaceInTextContent = false;

    return 0;
}

int handleAttributeValue(ParseState *parseState)
{
    HtmlTag *tag = peekStack(parseState->htmlTags);
    HtmlAttribute *attr = tag->attributes[tag->attributeCount - 1];
    attr->attributeValue = getPointer(parseState, sizeof(char) * parseState->currentIndex + 1);
    if (attr->attributeValue == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("attributeName");
        exit(EXIT_FAILURE);
    }

    // for (int j = 0; j < parseState->currentIndex; j++)
    // {
    //     attr->attributeValue[j] = parseState->currentItem[j];
    // }
    copyCurrentItem(parseState, attr->attributeValue);

    attr->attributeValue[parseState->currentIndex] = '\0';
    parseState->currentIndex = 0;
    parseState->currentItem[0] = '\0';
    parseState->attributeNameAdded = false;
    parseState->attributeValueMark = '\0';
    parseState->nonWhiteSpaceInTextContent = false;

    return 0;
}

int handleNewAttribute(ParseState *parseState)
{
    HtmlTag *tag = peekStack(parseState->htmlTags);
    if (tag->attributeCount == 0)
    {
        tag->attributes = getPointer(parseState, sizeof(HtmlAttribute *));
        if (!tag->attributes)
        {
            printf("Error Code: %d\n", errno);
            perror("tag->attributes");
            exit(EXIT_FAILURE);
        }
    }
    else
    {
        size_t oldSize = sizeof(HtmlAttribute *) * (tag->attributeCount);
        size_t newSize = sizeof(HtmlAttribute *) * (tag->attributeCount + 1);
        HtmlAttribute **tmpAttributes = getPointerRealloc(parseState, tag->attributes, oldSize, newSize);
        if (!tmpAttributes)
        {
            printf("Error Code: %d\n", errno);
            perror("*tmpAttributes");
            exit(EXIT_FAILURE);
        }

        tag->attributes = tmpAttributes;
    }

    tag->attributes[tag->attributeCount] = getPointer(parseState, sizeof(HtmlAttribute));
    if (tag->attributes[tag->attributeCount] == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("htmlAttribute");
        exit(EXIT_FAILURE);
    }

    HtmlAttribute *attr = tag->attributes[tag->attributeCount];
    attr->attributeName = getPointer(parseState, sizeof(char) * parseState->currentIndex + 1);
    if (attr->attributeName == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("attributeName");
        exit(EXIT_FAILURE);
    }

    // for (int j = 0; j < parseState->currentIndex; j++)
    // {
    //     attr->attributeName[j] = parseState->currentItem[j];
    // }
    copyCurrentItem(parseState, attr->attributeName);

    attr->attributeName[parseState->currentIndex] = '\0';
    attr->attributeValue = NULL;
    tag->attributeCount++;
    parseState->currentIndex = 0;
    parseState->currentItem[0] = '\0';
    parseState->attributeNameAdded = true;
    parseState->nonWhiteSpaceInTextContent = false;

    return 0;
}

int handleNewTag(ParseState *parseState)
{
    HtmlTag *tag = getPointer(parseState, sizeof(HtmlTag));
    if (tag == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("htmlTags");
        exit(EXIT_FAILURE);
    }

    tag->children = NULL;
    tag->tagCount = 0;
    tag->maxSize = 0;

    HtmlTag *currentTag = peekStack(parseState->htmlTags);
    if (currentTag->tagCount == 0)
    {
        currentTag->children = getPointer(parseState, sizeof(HtmlTag *));
        currentTag->maxSize = sizeof(HtmlTag *);
        if (!currentTag->children)
        {
            printf("Error Code: %d\n", errno);
            perror("currentTag->children");
            exit(EXIT_FAILURE);
        }
    }
    else
    {
        size_t newSize = sizeof(HtmlTag *) * (currentTag->tagCount + 1);
        if (newSize > currentTag->maxSize)
        {
            newSize = sizeof(HtmlTag *) * (currentTag->tagCount * 2);
            HtmlTag **tmpTags = getPointerRealloc(parseState, currentTag->children, currentTag->maxSize, newSize);
            if (!tmpTags)
            {
                printf("Error Code: %d\n", errno);
                perror("*tmpTags");
                exit(EXIT_FAILURE);
            }

            currentTag->children = tmpTags;
            currentTag->maxSize = newSize;
        }
    }

    currentTag->children[currentTag->tagCount] = tag;
    currentTag->tagCount++;

    pushStack(parseState->htmlTags, tag);
    tag->attributeCount = 0;
    tag->tagName = getPointer(parseState, parseState->currentIndex + 1);
    if (tag->tagName == NULL)
    {
        printf("Error Code: %d\n", errno);
        perror("tagName");
        exit(EXIT_FAILURE);
    }

    // for (int j = 0; j < parseState->currentIndex; j++)
    // {
    //     if (parseState->currentItem[j] == '\n' || parseState->currentItem[j] == ' ')
    //     {
    //         break;
    //     }

    //     tag->tagName[j] = parseState->currentItem[j];
    // }

    copyCurrentItem(parseState, tag->tagName);

    tag->tagName[parseState->currentIndex] = '\0';
    parseState->currentIndex = 0;
    parseState->currentItem[0] = '\0';
    parseState->nonWhiteSpaceInTextContent = false;
    return 0;
}

int appendCharToItem(ParseState *parseState, char c)
{
    if (!parseState->inTag && !parseState->nonWhiteSpaceInTextContent && c != ' ' && c != '\n' && c != '\t' && c != '\r')
    {
        parseState->nonWhiteSpaceInTextContent = true;
    }

    size_t newSize = sizeof(char) * parseState->currentIndex;
    if (newSize >= parseState->maxSize)
    {
        newSize = parseState->maxSize * 2;
        void *tmp = getPointerRealloc(parseState, parseState->currentItem, parseState->maxSize, newSize);
        if (!tmp)
        {
            printf("Error Code: %d\n", errno);
            perror("*tmp");
            exit(EXIT_FAILURE);
        }

        parseState->currentItem = tmp;
        parseState->maxSize = newSize;
    }

    parseState->currentItem[parseState->currentIndex++] = c;

    return 0;
}
