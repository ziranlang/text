# Text

Portable text operations compile into ZX. Public entries include `ascii`,
`concat`, `fit`, `format`, `markdown`, `marked` and `utf8`.

C consumers can include `unicode.h` at build time for Unicode 15.1.0
classification, without a runtime service or dependency:

```c
#include "../text/unicode.h"

int letter_or_number = zx_text_is_alnum(0x754c);
int whitespace = zx_text_is_space(0x202f);
```

`zx_text_is_alnum` recognizes the Unicode Letter and Number general categories.
`zx_text_is_space` recognizes the Unicode `White_Space` property. Both take a
Unicode scalar as `uint32_t`, return zero or one, and return zero for surrogates
and values above U+10FFFF. Results do not depend on the host locale. These are
classification functions; they do not implement word segmentation or casing.

The generated ranges retain the Unicode license in the header and
`UNICODE-LICENSE.txt`. To regenerate, supply an extracted Unicode 15.1.0 UCD
folder to `python3 tools/unicode.py /path/to/ucd`, then apply the owning
checkout's C formatter. The generator verifies both input SHA-256 digests;
it never downloads or substitutes newer data. Sources are
[UnicodeData.txt](https://www.unicode.org/Public/15.1.0/ucd/UnicodeData.txt) and
[PropList.txt](https://www.unicode.org/Public/15.1.0/ucd/PropList.txt).

## Marked

`ziran/text/marked` provides the Marked 18.4.1 parser, lexer, tokenizers,
renderers, hooks and extension API. All three frontends call the same portable
C implementation. The npm package is used only for differential testing.

```ts
import { Marked, parseInline } from "ziran/text/marked";

const html = new Marked({ breaks: true }).parse("one\ntwo");
const inline = parseInline("**hello**");
```

```lua
local md = require("ziran/text/marked")
local html = md.parse("one\ntwo", table.torecord({breaks = true}))
local tokens = md.member(md.Lexer, "lexInline")("**hello**")
```

```c
#include <ziran_value.h>

zx_value render_hello(void) {
  return zxv_call1(zxv_import("ziran/text/marked", "parse"),
                   zxv_string("**hello**"));
}
```

Use `member` in Lua to read properties of callable exports and named fields
on arrays, such as `md.member(tokens, "links")` on a block token list. `Lexer.rules`
exposes regular expression sources, flags, `lastIndex`, `exec` and `test`
through ZX objects. Parsing itself uses C scanners. The renderer preserves
raw HTML, so treat output from untrusted Markdown as untrusted HTML.
See `MARKED-LICENSE.txt` for upstream attribution.
