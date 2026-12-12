# Text

Portable text operations compile into ZX. Public entries include `ascii`,
`concat`, `fit`, `format`, `markdown` and `utf8`.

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
