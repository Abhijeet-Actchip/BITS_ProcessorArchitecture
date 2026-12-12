#include <stdint.h>
/* Calculator input and output variables */
volatile int32_t operand1 = 20;
volatile int32_t operand2 = 10;

volatile int32_t result = 0;
volatile int32_t error = 0;

volatile char operation = '+';
/* Addition */
static int32_t add(int32_t a, int32_t b)
{
    return a + b;
}

/* Subtraction */
static int32_t subtract(int32_t a, int32_t b)
{
    return a - b;
}

/* Multiplication */
static int32_t multiply(int32_t a, int32_t b)
{
    return a * b;
}

/* Division */
static int32_t divide_numbers(int32_t a, int32_t b)
{
    if (b == 0)
    {
        error = 1;
        return 0;
    }
    return a / b;
}

/* Main Calculator Application */
int main(void)
{
    while (1)
    {
        error = 0;
        switch (operation)
        {
            case '+':
                result = add(operand1, operand2);
                break;

            case '-':
                result = subtract(operand1, operand2);
                break;

            case '*':
                result = multiply(operand1, operand2);
                break;

            case '/':
                result = divide_numbers(operand1, operand2);
                break;

            default:
                result = 0;
                error = 1;
                break;
        }
    }
}
