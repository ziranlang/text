# Changelog
## Unreleased
- Recover overwritten UTF-8 slices and validate contiguous edits with `overwrite.h`.
- Match paths against patterns with `**`, classes and braces in time linear in the path, with `glob.matches` or `path_glob.h`.
- Resolve dot segments in file and package module URLs.
- Identify UTF-8 and signed UTF-16 byte streams and convert unaligned UTF-16 in either byte order.
- Decode all 28 web single-byte encodings, Shift_JIS, EUC-JP, Big5, EUC-KR, GBK and gb18030 to UTF-8 with strict error reporting.
- Select Unicode 16 word segments in either direction with `word16.h` or use boundaries mode 7.
- `html/warnings.h` identifies obsolete but conforming HTML attributes on parsed elements.
- C99 search code can use ICU UTF-8 iteration, grapheme boundaries, NFKD decomposition, case folding and character properties.
- `charset.h` streams text to and from 44 legacy character sets, including Big5, GB18030, Shift_JIS and EUC.
- Regular expressions support lookahead, fixed-width lookbehind and UTF-8 character matching.
- Convert UTF-8 and UTF-32 buffers with explicit lengths and strict scalar validation.
- Unicode 17 normalization, case folding, text boundaries and bidirectional paragraph order are available in C99.
- CommonMark and GFM replace embedded NULs with U+FFFD before parsing.
- HTML `style`, `ul`, `li` and `param` elements reflect their `type` attribute. Links, forms, tables and legacy elements reflect names, alignment, sizes and boolean attributes. Frames and images reflect `longDesc`, frames reflect `src`, and URL username and password changes preserve other components. Inputs and embeds reflect spacing, and marquees expose their loop count. The parser closes paragraphs before `center` and `dir`.
- Serialized HTML shows the name of a customized element (`HtmlNode.is`) that has no `is` attribute.
- `marked` is now the module `ziran/marked`.
- `ziran_text.h` converts UTF-8 to and from UTF-16 and `wchar_t` on plain buffers, with a bounded output and exact error positions.
- Restore the Markdown cursor, line and span declarations from typed C99
  records, including optional editor fields and the exact inline style names.
- Share the byte-span pattern matcher through `pattern.h` and `pattern.matchAt`.
  Captures and errors use explicit offsets and status values; Lua retains its
  indexing, capture values and replacement callback policy.
- Share Unicode 15.1 full UTF-16 casing through `case.h` and the portable
  `casing` entry, including contextual sigma, expanding mappings, Turkic and
  Lithuanian modes. Preserve isolated surrogates and supplementary characters.
- Expose inert HTML fragment trees through `html_format`, sharing the native
  renderer's C99 tree builder, tokenizer and character references. Decode Lua
  UTF-8 input once and preserve parsed links, images, attributes and Unicode.
- Extend the shared Markdown C99 parser and renderer to pass all 652 official
  CommonMark 0.31.2 and 677 published GFM 0.29-gfm examples with exact HTML.
  Preserve Marked defaults, extension policies and full HTML5 named entities.
- Extract the complete Markdown block/inline grammar and HTML traversal into
  a shared portable core. Add neutral document and inline trees through
  `markdown_format` and the C99 `markdown_document.h` API. Reuse the core from
  Marked and UI/editor spans while retaining Marked defaults and callbacks.
- Decode Lua byte strings once before measuring UTF-8 size, encoding text or
  counting display cells. `byteLength("café")` now returns 5 in Lua.
- Share balanced string construction between CSV and JSON, and diagnostic
  type names between time and internationalization.
- Split URI references into borrowed ranges and resolve dot segments with a
  single path buffer in `uri.h`.
- The C99 byte regex engine supports longest matches, word boundaries and repeated captures with a bounded backtracking stack.
- Declare BSD-3-Clause in the package manifest and include the license in the package.
- Reuse Markdown blocks and rendered HTML across edits with `createDocument()`.
- Share UTF-8 encoding, Unicode 15.1 punctuation and symbol classification,
  and terminal cell widths across text, Marked and the terminal.
- Count Hangul Jamo Extended-B vowels and finals as joining, visible format
  characters as one cell and a lone skin tone as a wide swatch.
- Publish all seven entries directly from C and generate editor declarations.
- Add the portable `marked` entry for C, TypeScript and Lua, including Markdown parsing, token inspection and extensions.
- Keep completed Markdown spans styled when a paragraph exceeds the inline delimiter buffer.
- Expose portable Unicode 15.1.0 letter, number and whitespace classification in `unicode.h`, with pinned data provenance and regeneration tooling.
- Compile text, UTF-8, and Markdown directly into portable ZX.
