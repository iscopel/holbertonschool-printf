# printf AI Code Review: Error Handling and Edge Cases

Repository analyzed: [iscopel/holbertonschool-printf](https://github.com/iscopel/holbertonschool-printf), my fork of our team repository [1xfadwa/holbertonschool-printf](https://github.com/1xfadwa/holbertonschool-printf). The code analyzed is the team version at commit `c32c8d1`, and all line numbers in this report refer to that commit. The source code was not modified during the review. After the mentor evaluation, only comments in `handlers.c` were updated; the logic is the same.

This is a two-person team project. The section [Team collaboration](#team-collaboration) explains who did what. This review is individual work on my own copy of the project. My focus area is error handling and edge cases (5). AI (Claude) also helped me draft this report, the README and the changes after the mentor evaluation.

Blog post: [My printf Said "Success" While Printing Nothing](https://medium.com/@lamar0mohammed7/my-printf-said-success-while-printing-nothing-the-ai-reviewer-almost-noticed-fb59f5945daf) (same text in [POST.md](POST.md)).

## Team collaboration

The team is Lamar Alrusini ([iscopel](https://github.com/iscopel)) and Fadwa ([1xfadwa](https://github.com/1xfadwa)).

**Implementation.** We did not write one codebase together from the start. Each of us first built a separate `_printf`. We later chose one repository for the team, and we chose Fadwa's. That is why the code analyzed here comes from a single commit by Fadwa (`85c3d27`).

| Work | Lamar | Fadwa |
| --- | --- | --- |
| `_printf` implementation | A separate version with AI assistance, supporting `%c`, `%s`, `%%`, `%d` and `%i`. It is not the code in this repository | The version adopted by the team: `_printf.c`, `handlers.c`, `_putchar.c`, `main.h` |
| Review focus area | 5, Error Handling and Edge Cases | 2, Variadic Argument Handling |
| AI reviewer | Claude | ChatGPT |
| Changes after the mentor evaluation (this fork) | `README.md`, comments in `handlers.c`, corrections in the report and the post | Not part of this fork |

**Coordination.** We coordinated through text messages. We picked different focus areas so that our reviews of the same code would not overlap, and each of us wrote her own report and blog post.

**What I would do differently.** Working separately meant that the commit history does not show shared work on the code. Next time I would start from one repository, divide the functions before coding, and use branches and pull requests.

## Task 0: Codebase confirmation and global understanding

### 0.1 Codebase confirmation

I analyzed the `_printf` version our team adopted, from my fork. I read every source and header file and did not change any of them during the review. The code is four files, about 186 lines.

### Overall architecture

The code reads the format string once, from left to right. It looks up each specifier in a small table and prints every byte with its own `write` call.

| File | Lines | Role |
| --- | --- | --- |
| `main.h` | 25 | Include guard, headers, the `spec_t` struct, prototypes |
| `_printf.c` | 70 | `get_handler` (table lookup) and `_printf` (main loop) |
| `handlers.c` | 79 | `print_char`, `print_string`, `print_percent`, `print_int` |
| `_putchar.c` | 12 | `_putchar`, a wrapper around `write(1, &c, 1)` |

Execution flow:

1. If `format` is `NULL`, `_printf` returns -1 before `va_start`.
2. Normal characters go straight to `_putchar`.
3. On `%`, the loop moves to the next character. If it is `'\0'`, `_printf` calls `va_end` and returns -1.
4. `get_handler` returns the matching handler, or `NULL` if the character is not in the table.
5. A handler reads one argument and prints it. Without a handler, `%` and the character are printed as they are.
6. Every return value is added to `count`, which `_printf` returns at the end.

### Where errors and edge cases are decided

This is the part of the code my focus area covers.

| Situation | Location | What the code does |
| --- | --- | --- |
| `format` is `NULL` | `_printf.c:42-43` | Returns -1 |
| Format ends with `%` | `_printf.c:50-54` | Calls `va_end`, returns -1, keeps what was already printed |
| Specifier not in the table | `_printf.c:58-62` | Prints `%` and the character, reads no argument |
| `%s` with `NULL` | `handlers.c:27-28` | Prints `(null)` |
| Negative numbers and `INT_MIN` | `handlers.c:62-66` | Prints `-`, then builds the value without signed overflow |
| `write` fails | `_putchar.c` | `_putchar` returns -1; each caller treats it differently |

**Memory:** there is no `malloc` and no global state.

### Known constraints

These are the usual Holberton `printf` rules. At commit `c32c8d1`, the repository did not list them; the README now does.

- Compiled with `gcc -Wall -Werror -Wextra -pedantic -std=gnu89`.
- Betty style, no global variables, at most 5 functions per file.
- Allowed functions: `write`, `malloc`, `free`, `va_start`, `va_end`, `va_copy`, `va_arg`.
- `_printf` returns the number of characters printed, or -1 on error.

The code supports only `c`, `s`, `%`, `d` and `i`. It has no flags, width, precision, length modifiers or buffer.

## Task 1: Focus area selection

**Selected focus area: 5, Error Handling and Edge Cases.**

**Why it matters in `printf`:** `printf` gives the caller two things: the printed text and a return value. The return value is the only way to know if printing failed, so it must be the exact count on success and -1 on error. `printf` also accepts input it cannot check, like any format string and any arguments, and it depends on `write`, which can fail. Bad input and failed writes both have to end in a clear, predictable result.

**Why it matters in this codebase:** the code has three different reactions to a `write` failure. `_printf` and `print_int` add -1 to the count, `print_string` ignores it, and nothing turns it into a real error. It also prints standard formats like `%ld` literally without reading their argument. I wanted to measure what the return value says in these cases.

The deep analysis covers:

- **The return-value contract:** is the result the real count on success and -1 on failure?
- **Malformed formats:** a trailing `%`, unknown specifiers, and standard modifiers the code does not support.
- **Boundary values:** `NULL` format, `NULL` string, empty strings, `0`, `INT_MIN`, and `'\0'` for `%c`.
- **`write` failures:** what `_printf` returns when nothing can be printed.

How `va_list` is passed between functions is discussed only at a high level.

## Task 2: AI-assisted code review

I used Claude (Anthropic) as the reviewer. It received the full codebase and was asked for review feedback only. The complete response is in the appendix at the end of this report.

### Exact prompt used (verbatim)

```text
You are reviewing a C implementation of printf written for the Holberton School
printf project. It must compile with gcc -Wall -Werror -Wextra -pedantic -std=gnu89
and may only use write, malloc, free, va_start, va_end, va_copy and va_arg.
_printf must return the number of characters printed, or -1 on error.

The full code (main.h, _printf.c, _putchar.c, handlers.c) is below.

Review the whole codebase for:
1. Code structure and readability
2. Logical correctness
3. Memory safety and low-level concerns
4. Edge cases and undefined behavior
5. Efficiency and architectural decisions

Give extra depth on error handling and edge cases: NULL inputs, malformed
format strings, unsupported specifiers, integer limits, and what _printf returns
when write() fails.

For every finding, state:
- file and line
- what happens, with a concrete example call
- the exact output and return value you expect for that call
- severity (Critical / High / Medium / Low)
- confidence (High / Medium / Low), and whether you verified it or reasoned it

Do not rewrite, fix or optimize the code. Review only.

[full contents of main.h, _printf.c, _putchar.c and handlers.c]
```

I asked for the exact output and return value of every example. That made each claim something I could test. I also asked the AI to say whether it ran the code, so I could compare its confidence with the real results.

### Summary of the response

The AI said it reasoned from the code and did not compile or run anything.

| ID | Finding | Severity (as given) | Location |
| --- | --- | --- | --- |
| A1 | `specs` table rebuilt on every call; could be `static const` | Low | `_printf.c:11-18` |
| A2 | `spec_t` is in the public header | Low | `main.h` |
| A3 | Function-pointer return type is hard to read | Low | `_printf.c:9` |
| A4 | Unknown specifier printed as is: `[%q]` returns 4 | Medium | `_printf.c:58-62` |
| A5 | `%ld`, `% d`, `%5d`, `%u` not parsed and read no argument; `"%ld %s"` will likely crash | High | `_printf.c:55-62` |
| A6 | `abc%` prints `abc` and returns -1 | Medium | `_printf.c:50-54` |
| A7 | `NULL` format returns -1 | Correct | `_printf.c:42-43` |
| A8 | Empty format returns 0 | Correct | `_printf.c` |
| A9 | `NULL` string prints `(null)`; undefined in ISO C | Low | `handlers.c:27-28` |
| A10 | `str` should be `const char *` | Low | `handlers.c:24` |
| A11 | `INT_MIN` printed without signed overflow | Correct | `handlers.c:62-66` |
| A12 | `0` prints `0` | Correct | `handlers.c:71-77` |
| A13 | `%c` with `'\0'` writes and counts a NUL byte | Low | `handlers.c:11` |
| A14 | `write` errors handled inconsistently; with stdout closed the result is meaningless, usually negative (`"Hello"` returns -5) | High | `_printf.c`, `handlers.c`, `_putchar.c` |
| A15 | `count` can overflow `int` | Low | `_printf.c:39` |
| A16 | `va_list` passed by value and reused | High | `_printf.c:57` |
| A17 | Missing arguments are undefined; suggests a `format` attribute | Medium | `_printf.c` |
| A18 | One `write` per byte | Medium | `_putchar.c` |
| A19 | Linear table search is not a performance problem | Low | `_printf.c:21-26` |

## Task 3: Analysis and critique of the AI feedback

I tested the AI's predictions of exact output and return value. They were all correct. Its weak points were completeness and severity: it missed a case where total failure is reported as success, and it rated a crash on a standard format too low.

### Verification runs

I wrote a test file in `/tmp`, outside the repository. Each call prints its text to stdout and its return value to stderr, so I can still see the return value when stdout is closed. I built it with the project flags. There were no warnings.

```text
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 -I. *.c /tmp/edge_test.c -o /tmp/edge
/tmp/edge          # (a) normal run
/tmp/edge >&-      # (b) stdout closed, every write() fails
/tmp/edge crash    # (c) _printf("%ld %s\n", 5L, "x")
```

Ubuntu, x86-64. `git status` stayed clean.

| Test | Call | (a) Output | (a) Return | (b) Return |
| --- | --- | --- | --- | --- |
| T1 | `_printf(NULL)` | nothing | -1 | -1 |
| T2 | `_printf("")` | nothing | 0 | 0 |
| T3 | `_printf("abc%")` | `abc` | -1 | -1 |
| T4 | `_printf("[%q]")` | `[%q]` | 4 | -4 |
| T5 | `_printf("[%ld]", 5L)` | `[%ld]` | 5 | -5 |
| T6 | `_printf("[% d]", 42)` | `[% d]` | 5 | -5 |
| T7 | `_printf("[%s]", (char *)NULL)` | `[(null)]` | 8 | **4** |
| T8 | `_printf("[%d]", INT_MIN)` | `[-2147483648]` | 13 | -13 |
| T9 | `_printf("[%d]", 0)` | `[0]` | 3 | -3 |
| T10 | `_printf("[%c]", '\0')` | `[`, NUL, `]` | 3 | -3 |
| T11 | `_printf("%%%")` | `%` | -1 | -1 |
| T12 | `_printf("[%s]", "")` | `[]` | 2 | -2 |
| T13 | `_printf("Hello")` | `Hello` | 5 | -5 |
| T14 | `_printf("%ld %s\n", 5L, "x")` | `%ld`, then segmentation fault | none | not run |

### Classification of the review

| Category | Findings | My assessment |
| --- | --- | --- |
| Correct and useful | 4, 5, 6, 9, 14 | Real issues, all confirmed by my runs; severities discussed below |
| Correct, positive | 7, 8, 11, 12, 13 | Confirmed by T1, T2, T8, T9, T10 |
| Reasonable, not tested | 17, 19 | I agree from reading the code, but no run confirms them. For 17, a missing argument is undefined behavior, so one run would not prove anything. For 19, I did not measure performance |
| Correct, outside my focus | 16, 18 | True; not analyzed in depth here |
| Superficial or generic | 1, 2, 3, 10 | Style comments that would fit almost any student project |
| Unverified | 15 | Possible in theory; I did not test it |
| Incorrect or unsafe | None found | Every predicted output and return value I tested matched |

The AI was right every time it gave a number. My test calls add brackets around each conversion, and after counting those, every tested prediction matched, including `"Hello"` returning -5 with stdout closed.

### Where I disagree with the review

- **Finding 5 should be Critical, not High.** The AI said `"%ld %s"` "will likely crash". It crashed (T14). `%ld`, `%u` and `%5d` are normal C formats, so the user does not have to make a mistake to hit this. The return value also gives no warning: T5 and T6 return a positive count.
- **Finding 14 hides the worst case behind "usually negative".** T7 with stdout closed printed nothing and returned **+4**. Details are in the deep critique below.
- **Findings 4 and 5 are the same problem.** The AI listed them separately, with 4 as Medium. The rule "print unknown specifiers as they are and read no argument" is fine for `%q`, but it is the direct cause of the `%ld` crash.
- **Finding 17 is not free.** A `format` attribute would make gcc check arguments, but it would also warn about formats the code prints on purpose, like `%q`. It is a GNU extension, allowed under `gnu89`. The AI did not mention this trade-off.

### What the review missed

- **Failure reported as success.** With stdout closed, T7 returned +4.
- **No path turns a `write` failure into -1.** T1, T3 and T11 returned -1 with stdout closed, but only because of the format (`NULL` or a trailing `%`). The code never detected the failed writes.
- **Output before the crash.** In T14, `%ld` was already printed when the program crashed, so even the visible output is misleading.
- **`EINTR`.** A `write` interrupted by a signal returns -1 without a real failure. Neither the code nor the AI considers it. I did not test this.

### Deep critique: error handling and edge cases

The AI understood each error path on its own. It did not follow them to their effect on the caller.

1. **The return value can say "success" when everything failed.** With stdout closed, `_printf("[%s]", NULL)` returns +4:

   | Part | What happens | Added to `count` |
   | --- | --- | --- |
   | `[` | `_putchar` fails | -1 |
   | `(null)` | 6 writes fail; `print_string` ignores them and returns 6 | +6 |
   | `]` | `_putchar` fails | -1 |
   | **Total** | Nothing printed | **+4** |

   A caller who checks `if (_printf(...) < 0)` catches T4 to T13 by luck, because their totals happen to be negative. T7 passes as a normal 4-character print. This breaks the return-value contract in the worst way possible. The AI's own example (`"Hello"` returns -5) was correct, but "usually negative" made the problem sound smaller than it is.

2. **Malformed formats return -1 after printing.** T3 printed `abc` and T11 printed `%`, then both returned -1. A caller sees "error" while text is already on the screen. The AI caught this (finding 6) and rated it Medium. I agree.

3. **Unsupported standard formats shift every argument after them.** In T5 the `5L` stays unread. Here nothing comes after it, so the only symptom is wrong text. In T14 the next `%s` runs `va_arg(args, char *)`, but the next argument is `5L`, a `long`. The type given to `va_arg` must be compatible with the type of the actual argument. `long` and `char *` are not compatible, so this is **undefined behavior** (C11 §7.16.1.1). The segmentation fault is only one possible result: on my machine the value 5 was used as an address, and reading it crashed. The AI saw the mechanism but never called it undefined behavior, did not connect it to finding 4, and did not rate it as a crash on valid input.

4. **The boundary values are handled well.** `NULL` format, empty format, empty string, `0`, `INT_MIN` and `'\0'` all gave the right output and count (T1, T2, T8, T9, T10, T12). The `INT_MIN` method, `-(n + 1)` and then `+ 1` in unsigned arithmetic, avoids signed overflow. The AI explained it correctly.

5. **`(null)` is a choice, not a rule.** Passing `NULL` to `%s` is undefined behavior in ISO C. Printing `(null)` copies glibc. The AI said this clearly, and I agree.

**Uncertainty.** I did not test output longer than `INT_MAX` characters (finding 15), `EINTR`, or other C libraries. All runs were on one x86-64 machine. The `%ld` crash is undefined behavior, so the result is not guaranteed: another system might print garbage instead of crashing, but the call would still be wrong.

### Risk of trusting the review as written

The AI proposed no code, so nothing it said was unsafe to apply. The risk is in its wording. "High, likely" and "usually negative" both sound like problems for later. A reader who tests `"Hello"` with stdout closed, sees -5, and concludes errors are detected would be wrong. I found the two most serious problems only because the AI's exact predictions gave me something to test.

## Appendix: Full AI response

> **Overview.** A compact, table-driven `printf`. Parsing in `_printf`, dispatch through `get_handler`, conversions in `handlers.c`, output through `_putchar`. No dynamic memory. All findings below are reasoned from the code; nothing was compiled or run.
>
> **1. Structure and readability**
>
> - **A1** (`_printf.c:11–18`, Low, High confidence): the `specs` table is rebuilt on the stack on every call to `get_handler`. Declaring it `static const` would make intent clearer.
> - **A2** (`main.h`, Low, High): `spec_t` is an internal detail exposed in the public header.
> - **A3** (`_printf.c:9`, Low, Medium): the return type `int (*get_handler(char c))(va_list)` is hard to read; a `typedef` for the handler type would help.
>
> **2. Logical correctness**
>
> - **A4** (`_printf.c:58–62`, Medium, High): an unknown specifier is printed literally and consumes no argument. `_printf("[%q]")` prints `[%q]` and returns `4`.
> - **A5** (`_printf.c:55–62`, High, High): length modifiers and flags are not parsed. `_printf("[%ld]", 5L)` prints `[%ld]`, returns `5`, and **does not consume `5L`**. Any later conversion reads the wrong argument; `_printf("%ld %s", 5L, "x")` will likely crash because `5L` is read as a `char *`. Same for `"% d"`, `"%5d"`, `"%u"`.
> - **A6** (`_printf.c:50–54`, Medium, High): `_printf("abc%")` prints `abc` and returns `-1`. The caller receives "error" although 3 characters were written.
> - **A7** (`_printf.c:42–43`, correct, High): `_printf(NULL)` returns `-1` without calling `va_start`.
> - **A8** (`_printf.c`, correct, High): `_printf("")` returns `0`.
>
> **3. Memory safety and low-level concerns**
>
> - **A9** (`handlers.c:27–28`, Low, High): `_printf("%s", NULL)` prints `(null)` and returns `6`. This avoids a crash, but `NULL` for `%s` is undefined behavior in ISO C; `"(null)"` mimics glibc and is not guaranteed by the standard.
> - **A10** (`handlers.c:24`, Low, Medium): `str` should be `const char *`.
>
> **4. Edge cases and undefined behavior**
>
> - **A11** (`handlers.c:62–66`, correct, High): `INT_MIN` is handled without signed overflow: `-(n + 1)` is safe, then `+ 1` happens in unsigned arithmetic. `_printf("%d", INT_MIN)` prints `-2147483648` and returns `11`.
> - **A12** (`handlers.c:71–77`, correct, High): `0` prints `0` and returns `1`.
> - **A13** (`handlers.c:11`, Low, Medium): `%c` with `'\0'` writes a NUL byte and counts it; this matches `printf`.
> - **A14** (`_printf.c`, `handlers.c`, `_putchar.c`, **High**, High): `write` failures are not handled consistently.
>   - In `_printf` and `print_int`, `count += _putchar(...)` adds `-1` on failure, so the count **decreases**.
>   - In `print_string`, the result of `_putchar` is ignored and the function returns the string length anyway.
>   - Result: with stdout closed, `_printf` never returns a clean `-1`. It returns a meaningless number, usually negative. Example: `_printf("Hello")` with stdout closed returns `-5`.
> - **A15** (`_printf.c:39`, Low, Medium): `count` is an `int`; output longer than `INT_MAX` characters overflows it, which is undefined behavior for signed integers.
> - **A16** (`_printf.c:57`, High, High): `va_list` is passed by value to handlers and then reused; per C11 §7.16 its value in the caller is indeterminate afterwards. Works on x86-64 only because of how `va_list` is defined there.
> - **A17** (`_printf.c`, Medium, Medium): missing arguments (`_printf("%d")`) are undefined behavior; nothing in the code can detect it. Adding `__attribute__((format(printf, 1, 2)))` to the prototype would let gcc warn at call sites.
>
> **5. Efficiency and architecture**
>
> - **A18** (`_putchar.c`, Medium, High): one `write` system call per byte.
> - **A19** (`_printf.c:21–26`, Low, High): linear search over five entries is not a performance concern.
