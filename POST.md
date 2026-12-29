# My printf Said "Success" While Printing Nothing. The AI Reviewer Almost Noticed.

*Lamar Alrusini — Software Engineering trainee, Holberton School (Tuwaiq Academy)*

## 1. Introduction

For the Holberton School `printf` project, my teammate and I each built a `_printf` in C, then chose hers as the team version. That is the code reviewed here. It is small — four files, about 186 lines — and supports `%c`, `%s`, `%%`, `%d` and `%i`. The design is simple: `_printf` scans the format string, `get_handler` looks up a handler in a small table of function pointers, the handler pulls its argument with `va_arg`, and every byte goes out through `_putchar`, which calls `write(1, &c, 1)`.

In this follow-up project, I continued on my own copy of the team code and used an AI tool as a code reviewer. AI also helped me draft this post and the report. Then I evaluated the AI's review. The code was not modified during the review.

## 2. Focus Area: Error Handling and Edge Cases

I chose **error handling and edge cases**.

`printf` has two outputs: the text and the return value. The return value is the only way a caller can know whether printing worked, so it has a strict contract: the number of characters printed, or `-1` on error. At the same time, `printf` accepts input it cannot fully validate — any format string, any arguments — and it depends on `write`, which can fail. That combination makes error handling the place where a `printf` implementation is most likely to lie to its caller.

## 3. AI Prompt

I used Claude (Anthropic). This is the exact prompt, followed by the full source code:

```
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
```

The key design choice was asking for the **exact output and return value** of every example. That turned each AI claim into a test I could run.

## 4. Summary of AI Feedback

The AI returned 19 findings and said clearly that it had reasoned about the code without running it.

- **Structure:** minor style points — the dispatch table could be `static const`, the struct sits in the public header, the function-pointer syntax is hard to read.
- **Correctness:** unknown specifiers like `%q` are printed literally; length modifiers and flags (`%ld`, `% d`) are not parsed and consume no argument, which "will likely crash" a later `%s`; a trailing `%` returns `-1` after printing earlier text.
- **Edge cases:** `NULL` format returns `-1`; `NULL` string prints `(null)`; `INT_MIN` and `0` are handled correctly.
- **Write errors:** `_printf` adds `-1` to its count when `write` fails, and `print_string` ignores failures, so the return value becomes "a meaningless number, usually negative".
- **Other:** `va_list` passed by value, one `write` per byte, possible `int` overflow of the count.

## 5. Critical Evaluation

I wrote a test driver outside the repository that prints each call's output to stdout and its return value to stderr. Then I ran it three times: normally, with stdout closed (`./edge >&-`, so every `write` fails), and with a crash case. The build produced no warnings.

**The AI's examples were all correct.** `[%q]` returned 4. `abc%` printed `abc` and returned `-1`. `INT_MIN` printed `-2147483648`. `"Hello"` with stdout closed returned `-5`, exactly as predicted. On accuracy, I have no complaint.

The problems were in what it did not say.

### "Usually negative" hides the worst case

With stdout closed, this call printed **nothing** and returned **+4**:

```c
_printf("[%s]", (char *)NULL);
```

The `[` and `]` each add `-1` to the count. But `print_string` ignores every failed write and returns 6, the length of `"(null)"`. So: `-1 + 6 - 1 = 4`.

A caller who checks `if (_printf(...) < 0)` catches most failures by luck, because the count happens to go negative. Here, total failure looks like a successful 4-character print. The AI's phrase "usually negative" was technically true — and it hid the one case where the error is reported as success.

I also noticed that some calls returned exactly `-1` with stdout closed. That looks like correct error reporting, but it is a coincidence: those calls returned `-1` because of the format (NULL, trailing `%`), not because the code detected the failed write. No path in the code ever converts a `write` failure into `-1`.

### I disagree with the severity of the `%ld` finding

The AI rated it High and said `"%ld %s"` would "likely" crash. My run crashed with a segmentation fault — after already printing `%ld `.

I would rate it **Critical**. `%ld`, `%u` and `%5d` are ordinary C formats; the user does not have to make a mistake to trigger this. Because the unsupported conversion consumes no argument, every later conversion reads the wrong one, and a `%s` turns that into an invalid pointer. The AI also listed "unknown specifiers are printed literally" as a separate, minor finding without connecting the two: that single error-handling policy is the root cause of the crash.

### What I could not verify

The AI said the `int` count could overflow on very long output. That is true in theory, but I did not produce over two billion characters, so I leave it unverified. Neither the code nor the AI considered `write` being interrupted by a signal (`EINTR`); I did not test that either.

### Superficial feedback

Four findings were style comments (`static const`, `const char *`, the header layout, the function-pointer syntax). They are not wrong, but they would apply to almost any student project and say nothing about correctness.

## 6. Reflection on AI as a Reviewer

**Strengths.** The AI reasoned accurately about deterministic code: every concrete prediction matched my run. It respected the "review only" rule, cited lines, and admitted it had not run anything.

**Limitations.** It was precise about *what* happens and weak on *how bad* it is. It softened a crash on standard formats to "likely" and summarized a return value that can report failure as success as "usually negative". It also treated related findings as separate items instead of tracing them to a common cause.

**Risks in low-level C.** In systems code, the danger is often not a wrong statement but a correct statement with the wrong weight. A reviewer who reads "High, likely" and "usually negative" may move on. I only found the two most serious problems because the AI's own predictions gave me something concrete to test.

## 7. Conclusion

Should AI be trusted to review systems code? As a **first-pass reviewer**, yes — especially if the prompt forces it to make testable predictions. As the **final judge of severity**, no. The AI told me what my `printf` does; running the code told me how much it matters.

The most useful thing I learned was a prompting technique: ask the AI for the exact output and return value it expects. A claim you can test is worth far more than a claim you have to believe.

*#C #SystemsProgramming #CodeReview #AI #HolbertonSchool*
