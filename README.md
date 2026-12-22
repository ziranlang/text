# Text

Portable text operations compile into ZX. Public entries include `ascii`,
`casing`, `concat`, `fit`, `format`, `html_format`, `markdown`, `markdown_format`, `marked`
and `utf8`. See [HTML fragments](HTML-README.md) for the shared inert HTML tree
API used by document viewers and the native renderer.

`uri.h` separates URI syntax from application policy. `ziran_uri_split` returns
byte offsets and lengths into the original buffer. An absent query has offset
zero, while a trailing `?` has a nonzero offset and length zero. Pass an
undecoded reference so escaped delimiters stay within their components.
`ziran_uri_merge_path` returns a newly allocated path with dot segments
removed. Free it after use. The caller chooses whether to collapse empty
segments in relative paths and handles scheme rules, escaping and validation.

Each entry is a C module. Its exports serve C, TypeScript and Lua directly.
The `*.types.d.ts` inputs describe compile-time shapes. Run
`npm run bindings -- modules/text` in the SDK to update editor declarations.

C programs convert plain buffers with `zx_text_utf8_to_utf16`,
`zx_text_utf16_to_utf8`, `zx_text_utf8_to_wide` and `zx_text_wide_to_utf8` from
`ziran_text.h`. Each returns how much it read and wrote, and whether it stopped at
invalid text, a character cut off at the end, or a full output.

`utf8.byteLength(text)` counts the bytes that `utf8.encodeUtf8(text)` writes.
For example, `"café"` takes five bytes and `"😀"` takes four. These text
operations and `displayWidth` interpret Lua strings as UTF-8, replacing invalid
sequences with U+FFFD. Use `utf8.decodeUtf8(bytes)` for strict decoding. It
returns `undefined` for malformed UTF-8 or values outside the byte range.

`utf8.cellWidth(codepoint, ambiguousWide?)` returns the width of one Unicode
scalar. `utf8.displayWidth(text, ambiguousWide?)` counts terminal cells,
including combining marks, flag pairs, keycaps, presentation selectors and
joined emoji. Controls and default-ignorable format characters add no cells.
A skin tone joins the emoji before it and is a wide swatch alone. Visible
format characters such as Arabic number signs take one cell. The optional
flag makes East Asian ambiguous characters wide. These are terminal advances,
independent of font metrics. The xterm `unicode15` provider shares the rules
in `cells.h`.

C consumers can include `unicode.h` at build time for Unicode 15.1.0
classification, without a runtime service or dependency:

```c
#include "../text/unicode.h"

int letter_or_number = zx_text_is_alnum(0x754c);
int decimal_digit = zx_text_is_decimal(0x0665);
int whitespace = zx_text_is_space(0x202f);
```

`zx_text_is_alnum` recognizes the Unicode Letter and Number general categories.
`zx_text_is_decimal` recognizes category `Nd`, including non-ASCII decimal digits.
`zx_text_is_space` recognizes the Unicode `White_Space` property. These take a
Unicode scalar as `uint32_t`, return zero or one, and return zero for surrogates
and values above U+10FFFF. Results do not depend on the host locale. These are
classification functions; they do not implement word segmentation or casing.

The generated ranges retain the Unicode license in the header and
`UNICODE-LICENSE.txt`. To regenerate, supply an extracted Unicode 15.1.0 UCD
folder to `python3 tools/unicode.py /path/to/ucd`, then apply the owning
checkout's C formatter. The generator verifies all five SHA-256 digests.
It reads the local copies of
[UnicodeData.txt](https://www.unicode.org/Public/15.1.0/ucd/UnicodeData.txt),
[PropList.txt](https://www.unicode.org/Public/15.1.0/ucd/PropList.txt),
[EastAsianWidth.txt](https://www.unicode.org/Public/15.1.0/ucd/EastAsianWidth.txt),
[DerivedCoreProperties.txt](https://www.unicode.org/Public/15.1.0/ucd/DerivedCoreProperties.txt) and
[emoji-data.txt](https://www.unicode.org/Public/15.1.0/ucd/emoji/emoji-data.txt).

## Regular expressions in C99

Include `../text/regex.h` to compile a byte pattern once and search independent
buffers. Both lengths are explicit, so the buffers can contain zero bytes.

```c
#include "../text/regex.h"

ZxRegexError error;
const char pattern[] = "(?P<pair>[a-z]{2}){2}";
ZxRegex *program = zx_regex_compile(pattern, sizeof pattern - 1, 0, &error);
if (program) {
  ZxRegexMatch match;
  if (zx_regex_search(program, "--abcd", 6, 0, 0, 0, &match)) {
    /* Group 0 spans [2, 6). Group 1 is the final pair, [4, 6). */
  }
  zx_regex_free(program);
}
```

The search arguments after the buffer length are the starting byte offset,
`anchored` to require that start, and `fullmatch` to require the end of the
buffer. Set both flags to match the entire region. Unmatched groups have
start and end offsets of `-1`. A failed search with `match.error == ZX_REGEX_OK`
means no match. Other errors indicate a resource limit or allocation failure.

The engine supports alternation, classes, anchors, greedy and lazy repetition,
named and numbered captures and single-digit numeric backreferences. Word,
digit and space classes and case folding use ASCII. Compile flags are
`ZX_REGEX_IGNORECASE`, `ZX_REGEX_MULTILINE`, `ZX_REGEX_DOTALL` and
`ZX_REGEX_VERBOSE`. Limits are 31 capture groups, 96 levels of nesting,
128 classes, 2,048 compiled nodes and 200,000 steps per candidate start.

## Marked

`ziran/text/marked` provides the Marked 18.4.1 parser, lexer, tokenizers,
renderers, hooks and extension API. All three frontends call the same portable
C implementation. The npm package is used only for differential testing.

For an editor, keep one `createDocument()` result per Markdown source. Each
`parse` receives the entire current source, so callers need no edit offsets.
The document reuses settled blocks and their HTML, rechecks links and inline
state, and invalidates the cache on dialect changes. `stats()` reports block
count and reuse. `parseInline` caches identical synchronous input. Custom
renderers, hooks, tokenizers and token walkers run on every parse so their
side effects remain observable.

```ts
import { createDocument } from "ziran/text/marked";

const document = createDocument();
const first = document.parse("# Notes\n\nOne");
const edited = document.parse("# Notes\n\nTwo");
```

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

## Shared Markdown format

`markdown_format` exposes `parseDocument(source, options?)`,
`parseInline(source, options?)` and `renderHtml(document, options?)`. Its neutral
nodes have `kind`, original normalized `source`, optional `text`, `attributes`
and `children`. Documents contain `children`, resolved `references` and the
explicit dialect `options`. Change nodes before rendering to transform a
parsed document. Lists contain item nodes; tables contain row nodes whose
children are cells. The generic defaults disable GFM, breaks and pedantic mode.
`renderHtml` uses the document's options unless an override is supplied.

C99 clients may include `markdown_document.h` and use `ZxMarkdownDialect`,
`ZxMarkdownDocument`, `zx_markdown_parse`, `zx_markdown_inline` and
`zx_markdown_html`. Strings and neutral child arrays are portable `zx_value`
values managed by the ZX runtime. This header requires the ZX value API;
it is not a standalone native string parser. `markdown_format.h` separately
provides allocation-free, runtime-independent range recognition through a
character reader. All ranges use reader units; ZX consumers use UTF-16 units.

The complete block/inline grammar and HTML traversal now live in
`markdown_parser.h`, `markdown_blocks.h`, `markdown_inline.h` and
`markdown_render.h`. Marked uses that grammar with its own pinned defaults,
token objects, constructors, cache and extension/hook lifecycle. The public
format entry converts the grammar's working records to neutral document nodes.
The existing `markdown` UI/editor entry projects shared inline nodes into spans
and syntax ranges and shares block-marker recognition. Its line/cursor API
continues to be a line projection, not a full document renderer.

Reuse research: the existing Marked 18.4.1 C port (MIT, attribution retained in
`MARKED-LICENSE.txt`) already supplies portable block and inline parsing,
reference resolution and callback seams. Reuse it rather than adding a second
parser or a host backend. Reviewed CommonMark 0.31.2
(<https://spec.commonmark.org/0.31.2/>) and GFM 0.29-gfm
(<https://github.github.com/gfm/>) as normative references. MD4C
(<https://github.com/mity/md4c>, MIT) offers a compact C callback parser, but
replacing the existing grammar would require reimplementing Marked's pinned
lexing and extension behavior. No MD4C code was imported. The format policy
additionally implements exact specification serialization, complete HTML5 named
entities (CPython 3.13.0 data, `PYTHON-LICENSE.txt`) and explicit dialect
differences. `tools/markdown-entities.py` verifies the pinned source digest
before regenerating the entity table.

The independent standards runner exercises all 652 CommonMark 0.31.2 and all
677 published GFM 0.29-gfm examples against their original HTML. GFM examples
carry explicit upstream extension flags: base examples and extension examples
have different expectations for bare URLs and filtered HTML tags. The public
`gfm: true` option enables extensions by default; optional `autolinks` and
`tagfilter` flags select those policies explicitly. Mixed default GFM documents
have a separate cmark-gfm reference regression. See the SDK's
`tests/coverage/standards/MARKDOWN.md` for pinned fixtures, protocol and measured
execution paths. Passing examples does not prove every prose rule or arbitrary
input. Marked compatibility has a separate API oracle.

Focused validation from the SDK root:
`python3 tests/coverage/marked/format_run.py`; independent library composition:
`python3 tests/coverage/marked/format_compose.py`; pinned adapter validation:
`npm run coverage:marked`. Run heavy checks serially under the task's benchmark
lock. The focused runner checks source ranges with native ASan/UBSan, then
builds current-tree portable modules and exercises document editing/rendering,
forward references, lists/tables, non-ASCII text and editor caret/cursor state
in the interpreter and native compiler. It also exercises the public C99
document API using only the headers listed in the package manifest. The
composition runner independently builds format and editor
libraries, imports both binary images and checks their shared dependency.

`case.h` is a standalone C99 Unicode 15.1 UTF-16 casing core. Call
`zx_text_case_utf16(input, length, output, upper, mode)` with separate input
and output buffers and at least `3 * length` output units. It returns the
written unit count. Modes are default (0), Turkic (1), Lithuanian (2).
`casing.lowercase(text, mode)` and `casing.uppercase(text, mode)` expose the
same implementation to all frontends. The caller owns locale selection;
expansions, contextual final sigma, supplementary characters and lone
surrogates are preserved. Mapping data retain the Unicode license notices.

Reuse decision: the existing text core has Unicode 15.1 categories and UTF-8
encoding but lacked full casing. These mappings and algorithms come from
the SDK's existing Unicode 15.1 implementation (Unicode License V3 data,
BSD-3-Clause code); no host ICU dependency is needed for these operations.
The runtime string adapter and UI uppercase transform share this core.
