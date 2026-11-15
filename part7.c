#include "s3.h"

///Checks that all opening and closing parentheses match
///Uses a stack to handle nested parentheses
int valid_parentheses(char line[])
{
    char stack[MAX_LINE];
    int top = -1;

    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == '(')
        {
            ///Check that the stack is not full
            if (top + 1 >= MAX_LINE)
            {
                return 0;
            }

            ///Push the opening parenthesis onto the stack
            top++;
            stack[top] = '(';
        }
        else if (line[i] == ')')
        {
            ///Check that there is a matching opening parenthesis
            if (top == -1 || stack[top] != '(')
            {
                return 0;
            }

            ///Pop the matching opening parenthesis
            top--;
        }
    }

    ///The stack must be empty when all parentheses are matched
    return top == -1;
}