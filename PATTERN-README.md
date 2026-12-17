# Byte patterns

`pattern.h` matches byte spans using the Lua 5.1 pattern grammar. The C99 engine
borrows its input and capture storage, allocates nothing and returns explicit
error codes. It has no Ziran runtime, host I/O or Lua value dependencies.
Its consumers are the Lua string adapter and the portable `pattern.c` entry.

`matchAt(subjectBytes, patternBytes, start = 0)` matches once at a zero-based
byte offset. It returns `matched`, exclusive `end` (-1 on no match), `error`
(zero on a successful operation, including no match), and borrowed capture
offsets copied into records. A position capture has length -2; an unfinished
capture has length -1. Search and leading `^` handling belong to the caller.
Character classes retain C locale behavior. Inputs may contain NULs and need
no terminator. Invalid byte arrays and start offsets throw in the SDK adapter.

Reuse research: the existing Ziran `text/regex.h` has a different regex grammar
and cannot implement balanced `%b`, frontier `%f` and Lua capture semantics
unchanged. The engine is extracted from Ziran's `src/zx/lua/pattern.c`, checked
against Lua 5.1.5 `lstrlib.c` (MIT, Lua.org/PUC-Rio):
https://www.lua.org/source/5.1/lstrlib.c.html . The original attribution is
retained in `LUA-LICENSE.txt`. No external engine or system library is required.
Lua argument coercion, one-based indices, errors, result expansion, replacement
callbacks and iterator state remain in the Lua adapter. The engine checks span
bounds rather than relying on a sentinel byte after the pattern.
