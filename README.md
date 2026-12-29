# Custom _printf implementation

A small version of the C standard library function `printf`, written in C for the Holberton School `printf` project. `_printf` reads a format string, replaces each conversion specifier with the matching argument, writes the result to standard output, and returns the number of characters printed.

This repository is a fork of the team project [1xfadwa/holbertonschool-printf](https://github.com/1xfadwa/holbertonschool-printf). It also contains an individual AI-assisted code review of the project: [ANALYSIS.md](ANALYSIS.md) and [POST.md](POST.md).

## Supported specifiers

| Specifier | Argument | Output |
| --- | --- | --- |
| `%c` | `int` | One character |
| `%s` | `char *` | A string, or `(null)` if the pointer is `NULL` |
| `%d`, `%i` | `int` | A signed decimal integer, including `INT_MIN` |
| `%%` | none | A percent sign |

## Requirements and constraints

- Ubuntu with `gcc`, compiled with `-Wall -Werror -Wextra -pedantic -std=gnu89`
- Code follows the Betty style
- No global variables, and at most 5 functions per file
- All prototypes are in `main.h`, which is include guarded
- Allowed functions and macros: `write`, `malloc`, `free`, `va_start`, `va_end`, `va_copy`, `va_arg`

## Compilation

The repository has no `main` function, so you need your own test file. From the root of the repository:

```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 -I. *.c /tmp/main.c -o /tmp/printf_test
/tmp/printf_test
```

The test file stays in `/tmp` so that no test code or binary is added to the repository.

## Usage

Prototype:

```c
int _printf(const char *format, ...);
```

Example `/tmp/main.c`:

```c
#include "main.h"

int main(void)
{
	int len;

	len = _printf("Hello, %s!\n", "Holberton");
	_printf("Printed %d characters\n", len);
	return (0);
}
```

Output:

```text
Hello, Holberton!
Printed 18 characters
```

## Examples

| Call | Output | Return value |
| --- | --- | --- |
| `_printf("Letter: %c\n", 'A')` | `Letter: A` | 10 |
| `_printf("%d and %i\n", 42, -7)` | `42 and -7` | 10 |
| `_printf("100%%\n")` | `100%` | 5 |
| `_printf("%d\n", INT_MIN)` | `-2147483648` | 12 |
| `_printf("%s\n", (char *)NULL)` | `(null)` | 7 |
| `_printf("%q\n")` | `%q` | 3 |
| `_printf("abc%")` | `abc` | -1 |
| `_printf(NULL)` | nothing | -1 |

The return value counts the newline. `INT_MIN` needs `#include <limits.h>`.

## How it works

1. `_printf` returns -1 if `format` is `NULL`. Otherwise it reads the format string from left to right.
2. Normal characters are written directly with `_putchar`.
3. After a `%`, `get_handler` searches a table of `spec_t` entries. Each entry links a specifier character to a function pointer.
4. The handler reads its argument with `va_arg`, prints it, and returns the number of characters.
5. An unknown specifier is printed as it is. A `%` at the end of the format makes `_printf` return -1.

| File | Content |
| --- | --- |
| `main.h` | Headers, the `spec_t` struct, prototypes |
| `_printf.c` | `get_handler` and `_printf` |
| `handlers.c` | `print_char`, `print_string`, `print_percent`, `print_int` |
| `_putchar.c` | `_putchar`, which writes one character with `write` |

## Testing notes

The edge cases were tested with a separate file outside the repository. Each call prints its text to stdout and its return value to stderr. The tests cover `NULL` and empty formats, a trailing `%`, unknown specifiers, a `NULL` string, `0`, `INT_MIN`, and a closed stdout (`/tmp/printf_test >&-`), which makes every `write` fail. The full results (T1 to T14) are in [ANALYSIS.md](ANALYSIS.md#verification-runs).

## Team

- Fadwa ([1xfadwa](https://github.com/1xfadwa)): the `_printf` implementation in this repository
- Lamar Alrusini ([iscopel](https://github.com/iscopel)): the error handling review, this README and the updated code comments

Details are in [ANALYSIS.md](ANALYSIS.md#team-collaboration).

## Known limitations

- Flags, width, precision and length modifiers are not supported. A format like `%ld` is printed as it is and its argument is not read, so a later specifier reads the wrong argument. This is undefined behavior and can crash the program.
- `va_list` is passed by value to the handlers and then used again in `_printf`. This works on x86-64, but the C standard does not guarantee it.
- If `write` fails, the return value is not reliable. It is not always -1.
- There is no buffer. Every character is a separate `write` call.
