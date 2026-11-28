// Primitive helper utilities, clamping, and screen control

#include "util.h"
#include <iostream>
#include <cstring>
#include <cstdlib>

using namespace std;

// Keep value within the given range
int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
        return minVal;

    if (val > maxVal)
        return maxVal;

    return val;
}


// Remove spaces from the start and end
// Remove whitespace from the start and end
void trimWhitespace(char* str)
{
    if (str == nullptr || str[0] == '\0')
        return;

    int start = 0;
    int end = strlen(str) - 1;

    // Remove whitespace from the beginning
    while (str[start] == ' ' ||
           str[start] == '\t' ||
           str[start] == '\r' ||
           str[start] == '\n')
    {
        start++;
    }

    // Remove whitespace from the end
    while (end >= start &&
          (str[end] == ' ' ||
           str[end] == '\t' ||
           str[end] == '\r' ||
           str[end] == '\n'))
    {
        end--;
    }

    int i = 0;

    while (start <= end)
    {
        str[i] = str[start];
        i++;
        start++;
    }

    str[i] = '\0';
}

// Compare two strings
bool stringEquals(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
        return false;

    return strcmp(a, b) == 0;
}


// Display a heading
void printHeader(const char* title)
{
    cout << "\n========== " << title << " ==========\n";
}


// Clear the screen
void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
