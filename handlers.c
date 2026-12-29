#include "main.h"

/**
 * print_char - prints a character
 * @args: va_list containing the character
 *
 * Return: 1 on success, -1 if the write fails
 */
int print_char(va_list args)
{
	char c = va_arg(args, int);

	return (_putchar(c));
}

/**
 * print_string - prints a string
 * @args: va_list containing the string
 *
 * Return: length of the string; failed writes are not detected
 */
int print_string(va_list args)
{
	char *str = va_arg(args, char *);
	int i = 0;

	if (str == NULL)
		str = "(null)";
	while (str[i])
	{
		_putchar(str[i]);
		i++;
	}
	return (i);
}

/**
 * print_percent - prints a percent sign
 * @args: va_list (unused)
 *
 * Return: 1 on success, -1 if the write fails
 */
int print_percent(va_list args)
{
	(void)args;
	return (_putchar('%'));
}

/**
 * print_int - prints an integer (%d and %i)
 * @args: va_list containing the integer
 *
 * Return: number of characters printed; each failed write subtracts 1
 */
int print_int(va_list args)
{
	int n = va_arg(args, int);
	unsigned int num;
	int count = 0;
	unsigned int div = 1;

	if (n < 0)
	{
		count += _putchar('-');
		/*
		 * -INT_MIN does not fit in an int, so -n would overflow.
		 * n + 1 is safe to negate; the missing 1 is added back
		 * after the cast, in unsigned arithmetic.
		 */
		num = (unsigned int)(-(n + 1)) + 1;
	}
	else
	{
		num = (unsigned int)n;
	}
	while (num / div >= 10)
		div *= 10;
	while (div > 0)
	{
		count += _putchar((num / div) % 10 + '0');
		div /= 10;
	}
	return (count);
}
