# The drafter

`python -m tools.draft_port` turns a routine of the disassembly into structured C. Its drafts are proved like any other C, with `tools.check_port`.

- `python -m tools.draft_port NAME ...` prints drafts.
- `--write` puts them in `port/src/`, in the file that matches `asm/`. A routine that is already there is replaced.
- Without names it takes every routine that is not in C yet.

## Steps

| File | What it does |
| --- | --- |
| `tools/live_out.py` | what each routine reads, changes and hands back |
| `tools/draft_flow.py` | splits the routine into blocks and follows every register, flag and stack byte through them |
| `tools/draft_values.py` | builds and shortens the expressions |
| `tools/draft_text.py` | picks what needs a variable, prints statements, finds `if`, loops and `switch` |
| `tools/draft_port.py` | names of fields, RAM and tables; writes the files |

1. Each register holds an expression, not a number. Where two paths meet with different values, the value becomes a variable. Where both bring the same one, also around a loop, it stays that expression.
2. A register is set before a call only if the called routine reads it, and handed back only if a caller reads it.
3. An expression is printed where it is used. If something it reads may have changed by then, it gets a variable where it was made.
4. A value pushed and pulled again is the same value. The C has no stack.
5. A jump out of two loops sets a `leaving` flag.

## Calls

`live_out` follows the stack too, because three things depend on it:

- `pha ... pla ... sta` reads A, though `pha` alone does not.
- A routine that saves X and restores it does not change X, so the caller keeps its own copy.
- A routine that sets the data bank or the direct page and does not restore it changes them for the caller.

The routines that swap stacks (`task_yield`, `task_wait`, `scheduler` and so on) are listed in `SWAPS_STACKS` in `tools/port_project.py`, because their stack cannot be followed.

## What it refuses

It prints the reason and leaves the routine out:

- it changes the interrupt mask or the stack pointer;
- it pulls what its caller pushed;
- a loop has two ways in.

## What the drafts lack

Variables are named after their field (`state`, `timer`) or plainly (`value_2`, `index`). An object's spare bytes are numbers, such as `0x3Cu`. Shared tails are copied where branches cross. Rename and tidy when you study a routine, then check it again.
