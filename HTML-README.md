# HTML fragments

`ziran/text/html_format` exports `parseFragment(source)`. It parses UTF-8 HTML
in a body context with scripting disabled and returns inert text and element
nodes. Element nodes retain their content attributes and parsed children.
Comments, document declarations and processing instructions are not content
nodes. Parsing does not activate URLs, execute handlers, or fetch resources.
Consumers choose which elements to display and how to resolve destinations.

This is the existing Ziran C99 HTML tree builder, tokenizer, storage and
character-reference core, extracted from `src/ui/html` without changing its
grammar. The native renderer includes the same sources. The reusable UI
Markdown document viewer combines this parser with `markdown_format`; it does
not introduce another Markdown or HTML grammar.

The native parser's named character references were generated from
[WHATWG entities.json](https://html.spec.whatwg.org/entities.json), SHA-256
`d741d877ac77c4194c4ad526b5b4a19aef8dfe411ab840a466891cdbb9f362e6`.
The WHATWG source is licensed under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
The generated table preserves that attribution. Ziran's C99 parser code is
covered by this package's BSD-3-Clause license.

Compile `html/warnings.c` with the parser and include `html/warnings.h` to
check parsed element attributes with `html_obsolete_warning(element, attribute)`.
It reports the [obsolete but conforming attributes](https://html.spec.whatwg.org/multipage/obsolete.html#warnings-for-obsolete-but-conforming-features)
that warrant a warning. Other conformance errors are outside this check.
