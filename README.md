# Text

Portable text operations compile into ZX. Public entries include `ascii`,
`casing`, `concat`, `fit`, `format`, `html_format`, `markdown`, `markdown_format`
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
`zx_text_utf16_to_utf8`, `zx_text_utf8_to_utf32`, `zx_text_utf32_to_utf8` (native-endian scalars), `zx_text_utf8_to_wide` and `zx_text_wide_to_utf8` from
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

## Path patterns

`glob.matches(pattern, path)` tells whether a path matches a pattern as ripgrep
and `.gitignore` files write them: `*`, `?`, `**` for any folders, `[a-z]`,
`[!a-z]` and `{a,b}`. A pattern covers the whole path, and only `**` and
classes cross a slash. For example, `**/*.env` matches `.env` and `app/.env`.
An invalid pattern throws.

C programs that check many paths compile a pattern once with
`ziran_glob_compile` from `path_glob.h` and give each thread its own working
memory of `ziran_glob_room` words. The time grows with the length of the path
times that of the pattern and never exponentially. The caller walks the folders.
`tests/path_glob.c` checks the rules and the errors.

## Unicode byte streams in C99

`unicode_input.h` uses the strict validators and scalar writer in `ziran_text.h`.
`zx_unicode_input(src, length)` recognizes valid UTF-8 and UTF-16 byte order marks.
A malformed stream with a UTF-8 signature is distinct from an unknown encoding.
For UTF-16, pass the payload after the signature and the detected order to
`zx_input_utf16(src, length, order, out, capacity)`. Both offsets count bytes.
An incomplete unit or pair reports `ZX_TEXT_SPLIT`. Pass a null output to measure.

## Web single-byte decoding in C99

`web_single.h` supports the 28 canonical single-byte names from the Encoding
Standard. Call `zx_web_single_open("IBM866", high)` with `uint32_t high[128]`,
then `zx_web_single_utf8(high, src, length, dst, capacity, &written)` with
`size_t written`. The caller handles BOMs and label resolution. Each byte needs
at most three UTF-8 bytes. The decoder stops before an unmapped byte or a short
write and reports how many complete output bytes it wrote, including NULs.

This profile reuses the packed tables and unpacker in `charset.h` and keeps web
mapping differences local. `tools/web_single.py` generates the four additional
tables from ICU 76. `tests/web_single.c` checks every byte against a checksum
from encoding_rs and tests short writes and invalid input.

## Web multibyte decoding in C99

`web_multibyte.h` shares the ICU tables and sequence reader with `charset.h`.
Open a `ZxCharset` with `zx_web_multi_open(&set, name)` using `Shift_JIS`,
`EUC-JP`, `Big5`, `EUC-KR`, `GBK` or `gb18030`. Convert complete buffers with
`zx_web_multi_utf8(&set, src, length, dst, capacity, &written)`. As with
`zx_web_single_utf8`, a false result leaves only a complete UTF-8 prefix.
Call `zx_charset_close(&set)` after the last conversion. The web profile
handles Shift_JIS byte 0x80 and rejects EUC-JP controls and vendor extensions.
Big5 and EUC-KR use the 2024-09-18 WHATWG indexes packed by `tools/web_multibyte.py`
with the existing charset compressor. The ICU indexes differ in their extension
ranges. See `WHATWG-LICENSE.txt` for the BSD terms.

## Legacy character sets in C99

`charset.h` converts a byte stream to Unicode and back for 44 character sets:
the ISO-8859, Windows and IBM code pages, KOI8, TIS-620, TCVN, ARMSCII-8, Big5,
Big5-HKSCS, EUC-TW, GB18030, EUC-KR, EUC-JP and Shift_JIS. Both directions are
portable C99 and need no host converter.

```c
#include "../text/charset.h"

ZxCharset set;
uint32_t codes[ZX_CHARSET_OUTPUT];
unsigned char bytes[ZX_CHARSET_OUTPUT];
if (zx_charset_open(&set, "KOI8-R")) {
  int characters = zx_charset_decode(&set, 0xf0, codes); // 1, U+041F
  int length = zx_charset_encode(&set, 0x41f, bytes);    // 1, 0xF0
  zx_charset_close(&set);
}
```

Feed one byte at a time and keep the stream between reads. Malformed input
becomes U+FFFD, and an ASCII byte after an unfinished character is read again,
so controls survive. `zx_charset_encode` returns -1 for a character the set
lacks and 0 for an invisible format character. ASCII controls always map to
themselves. ISO-2022 sets are not included.

The tables follow the converters of ICU 76, except ISO-8859-16, ISO-IR-111, TCVN
and ARMSCII-8, which come from iconv. `tools/charsets.py` regenerates them.
`python3 tests/charset.py` compares every one and two-byte sequence, the longer
forms and each character through U+2FFFF with both libraries.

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
named and numbered captures and single-digit numeric backreferences. Enable
`ZX_REGEX_LOOKAROUND` for positive and negative lookahead and fixed-width
lookbehind. The default unit is one byte. `ZX_REGEX_UTF8` counts characters in matches and lookbehind widths
while retaining byte offsets for the caller. Combine it with
`ZX_REGEX_UNICODE_CLASSES` to use Unicode word, digit and space classes.
`ZX_REGEX_SEPARATOR_SPACE` also treats ASCII file, group, record and unit
separators as whitespace. The default classes and case folding use ASCII.
Other compile flags are
`ZX_REGEX_IGNORECASE`, `ZX_REGEX_MULTILINE`, `ZX_REGEX_DOTALL` and
`ZX_REGEX_VERBOSE`. Add `ZX_REGEX_WORD_EDGES` to recognize `\<` and `\>`
as the start and end of a word.

`zx_regex_search_options` takes one extra argument before the result. Use
`ZX_REGEX_LONGEST` to prefer the longest match at the first matching byte,
with `ZX_REGEX_REPEAT_CAPTURES` to report the final greedy iteration of an
unbounded group. `ZX_REGEX_STRICT_END` requires `$` to reach the end outside
multiline mode. `ZX_REGEX_NOTBOL` and `ZX_REGEX_NOTEOL` exclude the two buffer
boundaries from line anchors. Options affect only that call. The original
`zx_regex_search` still returns the first successful path.

Limits are 31 capture groups, 96 levels of nesting,
128 classes, 2,048 compiled nodes and 200,000 steps per candidate start.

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

## Unicode 17.0.0

`standards.h` accepts Unicode scalar arrays with explicit lengths. Allocate
18 output scalars per input (check multiplication before allocating) for
`zx_unicode_transform`, which returns the length for NFD, NFC, NFKD, NFKC,
full, simple or Turkic folding. `zx_unicode_breaks` writes n+1 boundary flags
for default graphemes, words, sentences or line opportunities and returns
zero on allocation failure. `paragraph.h` provides `zx_unicode_paragraph`
for a single paragraph on one line, returning the base level or -1 on error.
Supply n characters and n indices for resolved levels and visual order.
X9 controls have level 255 and are omitted from the visual indices.

The bidi resolver adapts Ziran UI revision ffb4e001ca95 (BSD-3-Clause),
adding L1/L2 and recoverable allocation failures. The other algorithms use
Unicode UAX 15, 29 and 14 and CaseFolding data directly. This keeps the C99
core independent of ICU's C++ runtime and platform locale. Regenerate with
`python3 tools/standards.py UCD.zip > standards_data.h` from the official
[Unicode 17 archive](https://www.unicode.org/Public/17.0.0/ucd/UCD.zip)
under UNICODE-LICENSE.txt. Run `python3 tests/coverage/unicode-checks/run.py`
from the SDK root for all official vectors.

Import `ziran/text/standards.c` from ZX. `transform(text, mode)` takes
0–6 for NFD, NFC, NFKD, NFKC, full, simple and full Turkic folding respectively.
`boundaries(text, mode)` takes 0–3 for grapheme, word, sentence and line.
`visualOrder(text, direction)` takes -1 for automatic, 0 for LTR or 1 for RTL.
Both return zero-based scalar offsets. Lone surrogates become U+FFFD.
See `examples/core/unicode` in the SDK for six runnable frontends.

`boundaries(text, 5)` selects Unicode 16.0 extended grapheme clusters. Mode 6
selects legacy clusters for cursor motion. Both include the start and end as
scalar offsets, with `[0]` for empty text. Mode 0 keeps Unicode 17 behavior.

`grapheme16.h` accepts one scalar at a time in `zx_text_grapheme16`. Start
with a zero `uint16_t` state and keep it across styled spans. A nonzero
result starts a cluster. Pass 1 for extended or 0 for legacy throughout.
`grapheme16-utf8.h` provides boundary checks and strict previous/next cursor
positions in bytes on valid UTF-8. Supply a scalar-aligned byte offset.

This versioned UAX 29 profile uses the module’s grapheme rules with bounded
streaming state in place of a whole paragraph. The Unicode 16 properties
come from the MIT-licensed unicode-segmentation 1.12.0 data tables. See
`GRAPHEME-LICENSE.txt` and `UNICODE-LICENSE.txt`. Regenerate the compact
pages with `python3 tools/grapheme16.py PATH_TO_UNPACKED_CRATE`.

`boundaries(text, 4)` selects the Unicode 15.0 streaming line profile for
layouts that need stable legacy offsets. Empty text has no breaks. Nonempty
text always ends with a mandatory break. Mode 3 keeps Unicode 17 behavior.
For example, mode 4 keeps `$(` together even without a following digit.

`linebreak15.h` exposes `zx_text_line15(&state, scalar)` to incremental
renderers. Initialize `uint8_t state = 0` once per text. The return value is
`ZX_LB15_NONE`, `ZX_LB15_ALLOWED` or `ZX_LB15_MANDATORY` immediately before
the supplied scalar. Carry state over style boundaries, including empty runs.
Only append the final break when the whole nonempty text ends.

The existing Unicode 17 boundary core uses lookahead and different numeric
rules. This profile uses the Apache-2.0 `unicode-linebreak` 0.1.5 generated
transitions and Unicode 15 properties converted to C arrays. It maps complex
context characters to alphabetic, retains joiner suppression and avoids a
host ICU dependency. See `LINEBREAK-LICENSE.txt` and `UNICODE-LICENSE.txt`.
Regenerate with `python3 tools/linebreak15.py PATH_TO_CRATE` from this module,
then format the generated header with the SDK formatter.

### ICU search compatibility in C99

`<unicode/utf8.h>` provides `UChar32`, `U_SENTINEL`, `U8_IS_TRAIL`, `U8_NEXT`
and `U8_NEXT_UNSAFE`. Start at an accessible byte. `U8_NEXT` accepts a byte
limit or a negative length for NUL-terminated input. It uses the strict
`ziran_text.h` decoder and advances past the maximal malformed subpart on
error, returning `U_SENTINEL`. Use the unsafe form only after validation.

`<unicode/uchar.h>` provides `u_foldCase` with `U_FOLD_CASE_DEFAULT` or
`U_FOLD_CASE_EXCLUDE_SPECIAL_I`, and `u_isUWhiteSpace`. Folding uses the
Unicode 17 simple mappings in `standards.h`, so ẞ matches ß and ß stays one
scalar. `unicode.h` supplies the White_Space ranges, including NBSP and
excluding U+200B. These headers require no ICU library at runtime.

Use `u_isULowercase`, `u_isUUppercase` and `u_isUAlphabetic` for Unicode
properties. `u_isalnum` checks letter and decimal digit categories. To include
all numeric categories, test `U_GET_GC_MASK(c) & U_GC_N_MASK`.

`<unicode/ubrk.h>` supports `UBRK_CHARACTER` with the default Unicode 17
extended grapheme rules. It does not apply locale tailoring. `ubrk_open`
accepts UTF-16 and reports code unit offsets. For byte offsets, initialize a
`UText` with `UTEXT_INITIALIZER`, open it with `utext_openUTF8`, then call
`ubrk_setUText`. The wrapper borrows the bytes. The iterator computes the
boundaries when the text is set. Use `ubrk_first`, `ubrk_current` and
`ubrk_next` to navigate them. Close both the iterator and the wrapper.

`<unicode/unorm2.h>` provides `unorm2_getNFKDInstance` and
`unorm2_getDecomposition` for a single scalar. The latter returns the number
of UTF-16 units needed, or -1 when there is no decomposition. Check the
`UErrorCode` after each operation, including when sizing a buffer.

Run `sh tests/icu_break.sh` and `sh tests/icu_norm.sh` to compare boundaries,
properties and decomposition with native ICU. Both require ICU development
headers and `TMPDIR` set. Run `sh tests/icu.sh` in the Projects checkout.
The test compares native ICU with saved ZX images
for the API, the complete Xcode rollout `search.c`, and the file-search
`engine.c` UTF-8 validator extracted at test time. The probes use mappings
shared by ICU 76 and Unicode 17.

### Unicode 16 word selection

`boundaries(text, 7)` returns Unicode 16 word segment boundaries in scalar
positions, including zero and the end. Whitespace and punctuation are segments
too. The native `word16.h` cursor `zx_text_word16(bytes, length, reverse)`
returns the first segment end or the last segment start in valid UTF-8 bytes.
It needs no allocation. Pass the remaining slice to continue scanning.

The editor and terminal selection need the same directional behavior as
`unicode-segmentation` 1.12.0 (MIT, see `GRAPHEME-LICENSE.txt`). The existing
Unicode 17 paragraph mode remains independent. Generate the compact word and
emoji properties with `python3 tools/word16.py PATH_TO_UNPACKED_CRATE`.

`overwrite.h` records overwrite steps for text editors and terminal input.
Grapheme boundaries and read-only regions belong to the caller. A single
resizable buffer stores the original bytes and offsets for each step. Unlike
a general undo tree it only needs sequential recovery and suffix validation.
Run the C99 example with `cc -std=c99 tests/overwrite.c -o build/overwrite && build/overwrite`.
