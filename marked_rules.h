/* Public Lexer.rules data from marked 18.4.1 (MIT, see MARKED-LICENSE.txt).
 * Share identical patterns across dialects as in the upstream grammar.
 * The portable parser uses scanners and needs no regex engine to parse. */
static const struct {
  const char *pattern, *flags;
} expressions[] = {
    {"^( {0,3}> ?(?:(?![ \\t]*(?:\\n|$)| {4})(([^\\n]+(?:\\n(?! {0,3}((?:-[\\t "
     "]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:[ "
     "\\t\\n]|$)| {0,3}>| {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|\\d{1,9}[.)])(?:[ \\t]|\\n|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)|[ \\t]+\\n)[^\\n]+)*))|[^\\n]*)(?:\\n|$))(?: {0,3}> ?(?:(?![ "
     "\\t]*(?:\\n|$))(([^\\n]+(?:\\n(?! {0,3}((?:-[\\t ]*){3,}|(?:_[ "
     "\\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:[ \\t\\n]|$)| {0,3}>| "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|\\d{1,9}[.)])(?:[ \\t]|\\n|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)|[ \\t]+\\n)[^\\n]+)*))|[^\\n]*)(?:\\n|$))*",
     ""},
    {"^((?: {4}| {0,3}\\t)[^\\n]+(?:\\n(?:[ \\t]*(?:\\n|$))*)?)+", ""},
    {"^ {0,3}\\[((?!\\s*\\])(?:\\\\[\\s\\S]|[^\\[\\]\\\\\\n]|\\n(?![ \\t]*\\n))+)\\]: "
     "*(?:\\n[ \\t]*)?([^<\\s][^\\s]*|<(?:\\\\.|[^\\n<>\\\\])*>)(?:(?: +(?:\\n[ "
     "\\t]*)?| *\\n[ "
     "\\t]*)((?:\"(?:\\\\[\\s\\S]|[^\"\\\\])*\"|'(?:\\\\[\\s\\S]|[^'\\\\\\n]|\\n(?!\\n)"
     ")*'|\\((?:\\\\[\\s\\S]|[^()\\\\])*\\))))? *(?:\\n+|$)",
     ""},
    {"^ "
     "{0,3}(`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})([^\\n]*)(?:\\n|$)(?:|([\\s\\S]*?)(?:\\n|$"
     "))(?: {0,3}(?:(?=`)\\1`*|(?=~)\\1~*)[ \\t]*(?=\\n|$)|$)",
     ""},
    {"^ {0,3}(#{1,6})(?=[ \\t\\n]|$)(.*)(?:\\n+|$)", ""},
    {"^ {0,3}((?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)", ""},
    {"^ "
     "{0,3}(?:<(script|pre|style|textarea)(?:[\\s>]|$)[\\s\\S]*?(?:<\\/"
     "\\1>[^\\n]*\\n*|$)|<!--(?:-?>|[\\s\\S]*?(?:-->|$))[^\\n]*(\\n+|$)|<\\?[\\s\\S]*?("
     "?:\\?>[^\\n]*\\n*|$)|<![A-Z][\\s\\S]*?(?:>[^\\n]*\\n*|$)|<!\\[CDATA\\[[\\s\\S]*?("
     "?:\\]\\]>[^\\n]*\\n*|$)|<\\/"
     "?(address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/?>|$)[\\s\\S]*?(?:(?:\\n[ "
     "\t]*)+\\n|$)|<(?!(?:script|pre|style|textarea)(?![a-z0-9-]))([a-z][a-z0-9-]*)(?:["
     " \\t]+[a-zA-Z:_][\\w.:-]*(?:[ \\t]*=[ \\t]*\"[^\"\\n]*\"|[ \\t]*=[ "
     "\\t]*'[^'\\n]*'|[ \\t]*=[ \\t]*[^\\s\"'=<>`]+)?)*?[ \\t]*\\/?>(?=[ "
     "\\t]*(?:\\n|$))[\\s\\S]*?(?:(?:\\n[ \t]*)+\\n|$)|<\\/[a-z][a-z0-9-]*\\s*>(?=[ "
     "\\t]*(?:\\n|$))[\\s\\S]*?(?:(?:\\n[ \t]*)+\\n|$))",
     "i"},
    {"^(?! {0,3}(?:[*+-]|\\d{1,9}[.)]) |(?: {4}| {0,3}\\t)| "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| {0,3}#{1,6}(?:[ \\t\\n]|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[))((?:.|\\n(?![ \\t]*\\n| {0,3}(?:[*+-]|\\d{1,9}[.)]) | "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| {0,3}#{1,6}(?:[ \\t\\n]|$)| "
     "{0,3}(?:(?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)))+?)\\n {0,3}(=+|-+)[ \\t]*(?:\\n+|$)",
     ""},
    {"^(?! {0,3}(?:[*+-]|\\d{1,9}[.)]) | {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| "
     "{0,3}>| {0,3}#{1,6}(?:[ \\t\\n]|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[))((?:.|\\n(?![ \\t]*\\n| {0,3}(?:[*+-]|\\d{1,9}[.)]) | "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| {0,3}#{1,6}(?:[ \\t\\n]|$)| "
     "{0,3}(?:(?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)))+?)\\n {0,3}(=+|-+)[ \\t]*(?:\\n+|$)",
     ""},
    {"^( {0,3}(?:[*+-]|\\d{1,9}[.)]))([ \\t][^\\n]*?)?(?:\\n|$)", ""},
    {"^(?:[ \\t]*(?:\\n|$))+", ""},
    {"^([^\\n]+(?:\\n(?! {0,3}((?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ "
     "\\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:[ \\t\\n]|$)| {0,3}>| "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|0{0,8}1[.)])[ \\t]+[^ \\t\\n]| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)|[ \\t]+\\n)[^\\n]+)*)",
     ""},
    {"", ""},
    {"^[^\\n]+", ""},
    {"^(?! {0,3}(?:[*+-]|\\d{1,9}[.)]) |(?: {4}| {0,3}\\t)| "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| {0,3}#{1,6}(?:[ \\t\\n]|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)| {0,3}\\|?(?:[:\\- ]*\\|)+[\\:\\- ]*\\n)((?:.|\\n(?![ \\t]*\\n| "
     "{0,3}(?:[*+-]|\\d{1,9}[.)]) | {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| "
     "{0,3}#{1,6}(?:[ \\t\\n]|$)| {0,3}(?:(?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ "
     "\\t]*){3,})(?:\\n+|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)| {0,3}\\|?(?:[:\\- ]*\\|)+[\\:\\- ]*\\n))+?)\\n {0,3}(=+|-+)[ "
     "\\t]*(?:\\n+|$)",
     ""},
    {"^(?! {0,3}(?:[*+-]|\\d{1,9}[.)]) | {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| "
     "{0,3}>| {0,3}#{1,6}(?:[ \\t\\n]|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)| {0,3}\\|?(?:[:\\- ]*\\|)+[\\:\\- ]*\\n)((?:.|\\n(?![ \\t]*\\n| "
     "{0,3}(?:[*+-]|\\d{1,9}[.)]) | {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| "
     "{0,3}#{1,6}(?:[ \\t\\n]|$)| {0,3}(?:(?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ "
     "\\t]*){3,})(?:\\n+|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)| {0,3}\\|?(?:[:\\- ]*\\|)+[\\:\\- ]*\\n))+?)\\n {0,3}(=+|-+)[ "
     "\\t]*(?:\\n+|$)",
     ""},
    {"^([^\\n]+(?:\\n(?! {0,3}((?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ "
     "\\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:[ \\t\\n]|$)| {0,3}>| "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|0{0,8}1[.)])[ \\t]+[^ \\t\\n]| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)| *([^\\n ].*)\\n {0,3}((?:\\| *)?:?-+:? *(?:\\| *:?-+:? *)*(?:\\| "
     "*)?)(?:\\n|$)|[ \\t]+\\n)[^\\n]+)*)",
     ""},
    {"^ *([^\\n ].*)\\n {0,3}((?:\\| *)?:?-+:? *(?:\\| *:?-+:? *)*(?:\\| "
     "*)?)(?:\\n((?:(?! *\\n| {0,3}((?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ "
     "\\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:[ \\t\\n]|$)| {0,3}>|(?: {4}| "
     "{0,3}\t)[^\\n]| {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|0{0,8}1[.)])[ \\t]| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)).*(?:\\n|$))*)\\n*|$)",
     ""},
    {"^( {0,3}> ?(?:(?![ \\t]*(?:\\n|$)| {4})(([^\\n]+(?:\\n(?! {0,3}((?:-[\\t "
     "]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:\\s|$)| "
     "{0,3}>| {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|\\d{1,9}[.)])(?:[ \\t]|\\n|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)|[ \\t]+\\n)[^\\n]+)*))|[^\\n]*)(?:\\n|$))(?: {0,3}> ?(?:(?![ "
     "\\t]*(?:\\n|$))(([^\\n]+(?:\\n(?! {0,3}((?:-[\\t ]*){3,}|(?:_[ "
     "\\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| {0,3}#{1,6}(?:\\s|$)| {0,3}>| "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)[^\\n]*(?:\\n|$)| "
     "{0,3}(?:[*+-]|\\d{1,9}[.)])(?:[ \\t]|\\n|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)|[ \\t]+\\n)[^\\n]+)*))|[^\\n]*)(?:\\n|$))*",
     ""},
    {"^ *\\[([^\\]]+)\\]: *<?([^\\s>]+)>?(?: +([\"(][^\\n]+[\")]))? *(?:\\n+|$)", ""},
    {"^(#{1,6})(.*)(?:\\n+|$)", ""},
    {"^ *(?:<!--(?:-?>|[\\s\\S]*?(?:-->|$))(?: "
     "*\\n|\\s*$)|<((?!(?:a|em|strong|small|s|cite|q|dfn|abbr|data|time|code|var|samp|"
     "kbd|sub|sup|i|b|u|mark|ruby|rt|rp|bdi|bdo|span|br|wbr|ins|del|img)\\b)\\w+(?!:|[^"
     "\\w\\s@]*@)\\b)[\\s\\S]+?<\\/\\1>(?: "
     "*\\n{2,}|\\s*$)|<(?!(?:a|em|strong|small|s|cite|q|dfn|abbr|data|time|code|var|"
     "samp|kbd|sub|sup|i|b|u|mark|ruby|rt|rp|bdi|bdo|span|br|wbr|ins|del|img)\\b)\\w+(?"
     "!:|[^\\w\\s@]*@)\\b(?:\"[^\"]*\"|'[^']*'|\\s[^'\"/>\\s]*)*?\\/?>(?: "
     "*\\n{2,}|\\s*$))",
     ""},
    {"^(.+?)\\n {0,3}(=+|-+) *(?:\\n+|$)", ""},
    {"^([^\\n]+(?:\\n(?! {0,3}((?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ "
     "\\t]*){3,})(?:\\n+|$)| *#{1,6} *[^\\n]|(?! {0,3}(?:[*+-]|\\d{1,9}[.)]) |(?: {4}| "
     "{0,3}\\t)| {0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| "
     "{0,3}#{1,6}(?:\\s|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[))((?:.|\\n(?![ \\t]*\\n| {0,3}(?:[*+-]|\\d{1,9}[.)]) | "
     "{0,3}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~{3,})| {0,3}>| {0,3}#{1,6}(?:\\s|$)| "
     "{0,3}(?:(?:-[\\t ]*){3,}|(?:_[ \\t]*){3,}|(?:\\*[ \\t]*){3,})(?:\\n+|$)| "
     "{0,3}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)))+?)\\n {0,3}(=+|-+)[ \\t]*(?:\\n+|$)| {0,3}>|[ \\t]+\\n)[^\\n]+)*)",
     ""},
    {"\\\\([\\p{P}\\p{S}])", "gu"},
    {"(`+)(?:[^`]|[^`][\\s\\S]*?[^`])\\1(?!`)|`+|\\\\([\\p{P}\\p{S}])", "gu"},
    {"^<([a-zA-Z][a-zA-Z0-9+.-]{1,31}:[^ "
     "\\x00-\\x1f<>]*|[a-zA-Z0-9.!#$%&'*+/"
     "=?_`{|}~-]+(@)[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?(?:\\.[a-zA-Z0-9](?:["
     "a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)+(?![-_]))>",
     ""},
    {"\\[(?:[^\\[\\]`]|(?<a>`+)[^`]+\\k<a>(?!`))*?\\]\\((?:\\\\[\\s\\S]|[^\\\\\\(\\)]|"
     "\\((?:\\\\[\\s\\S]|[^\\\\\\(\\)])*\\))*\\)|(?<!`)()(?<b>`+)[^`]+\\k<b>(?!`)|<(?! "
     ")[^<>]*?>",
     "g"},
    {"^( {2,}|\\\\)\\n(?!\\s*$)[ \\t]*", ""},
    {"^(`+)([^`]|[^`][\\s\\S]*?[^`])\\1(?!`)", ""},
    {"^(?:\\*+(?:((?!\\*)[\\p{P}\\p{S}])|([^\\s*]))?)|^_+(?:((?!_)[\\p{P}\\p{S}])|([^"
     "\\s_]))?",
     "u"},
    {"^[^_*]*?__[^_*]*?\\*[^_*]*?(?=__)|[^*]+(?=[^*])|(?!\\*)[\\p{P}\\p{S}](\\*+)(?=["
     "\\s]|$)|[^\\s\\p{P}\\p{S}](\\*+)(?!\\*)(?=[\\s\\p{P}\\p{S}]|$)|(?!\\*)[\\s\\p{P}"
     "\\p{S}](\\*+)(?=[^\\s\\p{P}\\p{S}])|[\\s](\\*+)(?!\\*)(?=[\\p{P}\\p{S}])|(?!\\*)["
     "\\p{P}\\p{S}](\\*+)(?!\\*)(?=[\\p{P}\\p{S}])|[^\\s\\p{P}\\p{S}](\\*+)(?=[^\\s\\p{"
     "P}\\p{S}])",
     "gu"},
    {"^[^_*]*?\\*\\*[^_*]*?_[^_*]*?(?=\\*\\*)|[^_]+(?=[^_])|(?!_)[\\p{P}\\p{S}](_+)(?=["
     "\\s]|$)|[^\\s\\p{P}\\p{S}](_+)(?!_)(?=[\\s\\p{P}\\p{S}]|$)|(?!_)[\\s\\p{P}\\p{S}]"
     "(_+)(?=[^\\s\\p{P}\\p{S}])|[\\s](_+)(?!_)(?=[\\p{P}\\p{S}])|(?!_)[\\p{P}\\p{S}](_"
     "+)(?!_)(?=[\\p{P}\\p{S}])",
     "gu"},
    {"^\\\\([!\"#$%&'()*+,\\-./:;<=>?@\\[\\]\\\\^_`{|}~])", ""},
    {"^!?\\[((?:\\[(?:\\[(?:\\\\[\\s\\S]|[^\\[\\]\\\\])*\\]|\\\\[\\s\\S]|[^\\[\\]\\\\])"
     "*\\]|\\\\[\\s\\S]|`+(?!`)[^`]*?`+(?!`)|``+(?=\\])|[^\\[\\]\\\\`])*?)\\]\\([ "
     "\\t\\n]*(<(?:\\\\.|[^\\n<>\\\\])*>|(?!<)(?:\\\\[^ \\t\\n\\x00-\\x1f]|\\\\(?=[ "
     "\\t\\n])|[^ \\t\\n\\x00-\\x1f\\\\()]|\\((?:\\\\[^ \\t\\n\\x00-\\x1f]|\\\\(?=[ "
     "\\t\\n])|[^ \\t\\n\\x00-\\x1f\\\\()]|\\((?:\\\\[^ \\t\\n\\x00-\\x1f]|\\\\(?=[ "
     "\\t\\n])|[^ \\t\\n\\x00-\\x1f\\\\()]|\\((?:\\\\[^ \\t\\n\\x00-\\x1f]|\\\\(?=[ "
     "\\t\\n])|[^ \\t\\n\\x00-\\x1f\\\\()])*\\))*\\))*\\))+|(?=\\)))(?:(?:[ "
     "\\t]+(?:\\n[ \\t]*)?|\\n[ "
     "\\t]*)(\"(?:\\\\[\\s\\S]|[^\"\\\\])*\"|'(?:\\\\[\\s\\S]|[^'\\\\])*'|\\((?:\\\\["
     "\\s\\S]|[^()\\\\])*\\)))?[ \\t\\n]*\\)",
     ""},
    {"^!?\\[((?!\\s*\\])(?:\\\\[\\s\\S]|[^\\[\\]\\\\\\n]|\\n(?![ "
     "\\t]*\\n))+)\\](?:\\[\\])?",
     ""},
    {"^((?![*_])[\\s\\p{P}\\p{S}])", "u"},
    {"^!?\\[((?:\\[(?:\\[(?:\\\\[\\s\\S]|[^\\[\\]\\\\])*\\]|\\\\[\\s\\S]|[^\\[\\]\\\\])"
     "*\\]|\\\\[\\s\\S]|`+(?!`)[^`]*?`+(?!`)|``+(?=\\])|[^\\[\\]\\\\`])*?)\\]\\[((?!"
     "\\s*\\])(?:\\\\[\\s\\S]|[^\\[\\]\\\\\\n]|\\n(?![ \\t]*\\n))+)\\]",
     ""},
    {"!?\\[((?:[^\\[\\]\\\\`]*(?:\\[(?:\\[(?:\\\\[\\s\\S]|[^\\[\\]\\\\])*\\]|\\\\["
     "\\s\\S]|[^\\[\\]\\\\])*\\]|\\\\[\\s\\S]|`+(?!`)[^`]*?`+(?!`)|``+(?=\\]))){0,999}?"
     "[^\\[\\]\\\\`]*?)\\]\\[((?!\\s*\\])(?:\\\\[\\s\\S]|[^\\[\\]\\\\]){1,999})\\]|!?"
     "\\[((?!\\s*\\])(?:\\\\[\\s\\S]|[^\\[\\]\\\\]){1,999})\\](?:\\[\\])?(?!\\()",
     "g"},
    {"^<!--(?:-?>|[\\s\\S]*?-->)|^<\\/"
     "[a-zA-Z][a-zA-Z0-9-]*\\s*>|^<[a-zA-Z][a-zA-Z0-9-]*(?:\\s+[a-zA-Z:_][\\w.:-]*(?:"
     "\\s*=\\s*\"[^\"]*\"|\\s*=\\s*'[^']*'|\\s*=\\s*[^\\s\"'=<>`]+)?)*?\\s*\\/"
     "?>|^<\\?[\\s\\S]*?\\?>|^<![a-zA-Z]+\\s[\\s\\S]*?>|^<!\\[CDATA\\[[\\s\\S]*?\\]\\]"
     ">",
     ""},
    {"^(`+|[^`])(?:(?= {2,}\\n)|[\\s\\S]*?(?:(?=[\\\\<!\\[`*_]|\\b_|$)|[^ ](?= "
     "{2,}\\n)))",
     ""},
    {"(?:[^?!.,:;*_'\"~()&]+|\\([^)]*\\)|&(?![a-zA-Z0-9]+;$)|[?!.,:;*_'\"~)]+(?!$))+",
     ""},
    {"^(~~?)(?=[^\\s~])((?:\\\\[\\s\\S]|[^\\\\])*?(?:\\\\[\\s\\S]|[^\\s~\\\\]))\\1(?=[^"
     "~]|$)",
     ""},
    {"^~~?(?:((?!~)[\\p{P}\\p{S}])|[^\\s~])", "u"},
    {"^[^~]+(?=[^~])|(?!~)[\\p{P}\\p{S}](~~?)(?=[\\s]|$)|[^\\s\\p{P}\\p{S}](~~?)(?!~)(?"
     "=[\\s\\p{P}\\p{S}]|$)|(?!~)[\\s\\p{P}\\p{S}](~~?)(?=[^\\s\\p{P}\\p{S}])|[\\s](~~?"
     ")(?!~)(?=[\\p{P}\\p{S}])|(?!~)[\\p{P}\\p{S}](~~?)(?!~)(?=[\\p{P}\\p{S}])|[^"
     "\\s\\p{P}\\p{S}](~~?)(?=[^\\s\\p{P}\\p{S}])",
     "gu"},
    {"^(?:\\*+(?:((?!\\*)(?!~)[\\p{P}\\p{S}])|([^\\s*]))?)|^_+(?:((?!_)(?!~)[\\p{P}\\p{"
     "S}])|([^\\s_]))?",
     "u"},
    {"^[^_*]*?__[^_*]*?\\*[^_*]*?(?=__)|[^*]+(?=[^*])|(?!\\*)(?!~)[\\p{P}\\p{S}](\\*+)("
     "?=~*(?:[\\s]|$))|(?:[^\\s\\p{P}\\p{S}]|~)(\\*+)(?!\\*)(?=~*(?:(?!~)[\\s\\p{P}\\p{"
     "S}]|$))|(?!\\*)(?!~)[\\s\\p{P}\\p{S}](\\*+)(?=~*[^\\s\\p{P}\\p{S}])|[\\s](\\*+)(?"
     "!\\*)(?=~*(?!~)[\\p{P}\\p{S}])|(?!\\*)(?!~)[\\p{P}\\p{S}](\\*+)(?!\\*)(?=~*(?!~)["
     "\\p{P}\\p{S}])|(?:[^\\s\\p{P}\\p{S}]|~)(\\*+)(?=~*[^\\s\\p{P}\\p{S}])",
     "gu"},
    {"^(?:[A-Za-z0-9.+-]+(?=@)|[^a-zA-Z0-9](?=(?:mailto|xmpp):)|(`+|~+|[^`~])(?:(?=[`~]"
     ")|(?= "
     "{2,}\\n)|(?=[a-zA-Z0-9.!#$%&'*+\\/"
     "=?_`{\\|}~-]+@)|[\\s\\S]*?(?:(?=[\\\\<!\\[`*~_]|\\b_|(?<![a-zA-Z])(?:[hH][tT][tT]"
     "[pP][sS]?|[fF][tT][pP]):\\/\\/|(?<![^\\s*_~(])www\\.|$)|[^ ](?= "
     "{2,}\\n)|[^a-zA-Z0-9](?=(?:mailto|xmpp):)|[^a-zA-Z0-9.!#$%&'*+\\/"
     "=?_`{\\|}~-](?=[a-zA-Z0-9.!#$%&'*+\\/=?_`{\\|}~-]+@))))",
     ""},
    {"^(?:mailto:[A-Za-z0-9._+-]+@[a-zA-Z0-9-_]+(?:\\.[a-zA-Z0-9-_]*[a-zA-Z0-9])+(?!["
     "\\w-])|xmpp:[A-Za-z0-9._+-]+@[a-zA-Z0-9-_]+(?:\\.[a-zA-Z0-9-_]*[a-zA-Z0-9])+(?!["
     "\\w-])(?:\\/[A-Za-z0-9@.]+)?)|^((?:[hH][tT][tT][pP][sS]?|[fF][tT][pP]):\\/\\/"
     "|www\\.)(?:[a-zA-Z0-9\\-]+\\.?)+[^\\s<]*|^[A-Za-z0-9._+-]+(@)[a-zA-Z0-9-_]+(?:\\."
     "[a-zA-Z0-9-_]*[a-zA-Z0-9])+(?![\\w-])",
     ""},
    {"^( *|\\\\)\\n(?!\\s*$)[ \\t]*", ""},
    {"^(?:[A-Za-z0-9.+-]+(?=@)|[^a-zA-Z0-9](?=(?:mailto|xmpp):)|(`+|~+|[^`~])(?:(?=[`~]"
     ")|(?= "
     "*\\n)|(?=[a-zA-Z0-9.!#$%&'*+\\/"
     "=?_`{\\|}~-]+@)|[\\s\\S]*?(?:(?=[\\\\<!\\[`*~_]|\\b_| "
     "*\\n|(?<![a-zA-Z])(?:[hH][tT][tT][pP][sS]?|[fF][tT][pP]):\\/\\/"
     "|(?<![^\\s*_~(])www\\.|$)|[^ ](?= "
     "*\\n)|[^a-zA-Z0-9](?=(?:mailto|xmpp):)|[^a-zA-Z0-9.!#$%&'*+\\/"
     "=?_`{\\|}~-](?=[a-zA-Z0-9.!#$%&'*+\\/=?_`{\\|}~-]+@))))",
     ""},
    {"^(?:\\*+(?:((?!\\*)(?![\\p{Pi}\\p{Ps}\"'])[\\p{P}\\p{S}])|([^\\s*]))?)|^_+(?:((?!"
     "_)(?![\\p{Pi}\\p{Ps}\"'])[\\p{P}\\p{S}])|([^\\s_]))?",
     "u"},
    {"^[^_*]*?__[^_*]*?\\*[^_*]*?(?=__)|[^*]+(?=[^*])|(?!\\*)[\\p{P}\\p{S}](\\*+)(?=["
     "\\s]|$)|[^\\s\\p{P}\\p{S}](\\*+)(?!\\*)(?=[\\s\\p{P}\\p{S}]|$)|(?!\\*)[\\s](\\*+)"
     "(?=[^\\s\\p{P}\\p{S}])|[\\s](\\*+)(?!\\*)(?=[\\p{P}\\p{S}])|(?!\\*)[\\p{P}\\p{S}]"
     "(\\*+)(?!\\*)(?=[\\p{P}\\p{S}])|(?:(?!\\*)[\\p{P}\\p{S}]|[^\\s\\p{P}\\p{S}])(\\*+"
     ")(?!\\*)(?=[^\\s\\p{P}\\p{S}])",
     "gu"},
    {"^[^_*]*?\\*\\*[^_*]*?_[^_*]*?(?=\\*\\*)|[^_]+(?=[^_])|(?!_)[\\p{P}\\p{S}](_+)(?=["
     "\\s]|$)|[^\\s\\p{P}\\p{S}](_+)(?!_)(?=[\\s\\p{P}\\p{S}]|$)|(?!_)[\\s](_+)(?=[^"
     "\\s\\p{P}\\p{S}])|[\\s](_+)(?!_)(?=[\\p{P}\\p{S}])|(?!_)[\\p{P}\\p{S}](_+)(?!_)(?"
     "=[\\p{P}\\p{S}])|(?:(?!_)[\\p{P}\\p{S}]|[^\\s\\p{P}\\p{S}])(_+)(?!_)(?=[^\\s\\p{"
     "P}\\p{S}])",
     "gu"},
    {"^!?\\[((?:\\[(?:\\[(?:\\\\[\\s\\S]|[^\\[\\]\\\\])*\\]|\\\\[\\s\\S]|[^\\[\\]\\\\])"
     "*\\]|\\\\[\\s\\S]|`+(?!`)[^`]*?`+(?!`)|``+(?=\\])|[^\\[\\]\\\\`])*?)\\]\\((.*?)"
     "\\)",
     ""},
    {"^!?\\[((?:\\[(?:\\[(?:\\\\[\\s\\S]|[^\\[\\]\\\\])*\\]|\\\\[\\s\\S]|[^\\[\\]\\\\])"
     "*\\]|\\\\[\\s\\S]|`+(?!`)[^`]*?`+(?!`)|``+(?=\\])|[^\\[\\]\\\\`])*?)\\]\\s*\\[([^"
     "\\]]*)\\]",
     ""},
};

static const struct {
  const char *scope, *dialect, *name;
  int expression;
} rules[] = {
    {"block", "normal", "blockquote", 0},
    {"block", "normal", "code", 1},
    {"block", "normal", "def", 2},
    {"block", "normal", "fences", 3},
    {"block", "normal", "heading", 4},
    {"block", "normal", "hr", 5},
    {"block", "normal", "html", 6},
    {"block", "normal", "lheading", 7},
    {"block", "normal", "lheadingAfterDef", 8},
    {"block", "normal", "list", 9},
    {"block", "normal", "newline", 10},
    {"block", "normal", "paragraph", 11},
    {"block", "normal", "table", 12},
    {"block", "normal", "text", 13},
    {"block", "gfm", "blockquote", 0},
    {"block", "gfm", "code", 1},
    {"block", "gfm", "def", 2},
    {"block", "gfm", "fences", 3},
    {"block", "gfm", "heading", 4},
    {"block", "gfm", "hr", 5},
    {"block", "gfm", "html", 6},
    {"block", "gfm", "lheading", 14},
    {"block", "gfm", "lheadingAfterDef", 15},
    {"block", "gfm", "list", 9},
    {"block", "gfm", "newline", 10},
    {"block", "gfm", "paragraph", 16},
    {"block", "gfm", "table", 17},
    {"block", "gfm", "text", 13},
    {"block", "pedantic", "blockquote", 18},
    {"block", "pedantic", "code", 1},
    {"block", "pedantic", "def", 19},
    {"block", "pedantic", "fences", 12},
    {"block", "pedantic", "heading", 20},
    {"block", "pedantic", "hr", 5},
    {"block", "pedantic", "html", 21},
    {"block", "pedantic", "lheading", 22},
    {"block", "pedantic", "lheadingAfterDef", 8},
    {"block", "pedantic", "list", 9},
    {"block", "pedantic", "newline", 10},
    {"block", "pedantic", "paragraph", 23},
    {"block", "pedantic", "table", 12},
    {"block", "pedantic", "text", 13},
    {"inline", "normal", "_backpedal", 12},
    {"inline", "normal", "anyPunctuation", 24},
    {"inline", "normal", "anyPunctuationOutsideCode", 25},
    {"inline", "normal", "autolink", 26},
    {"inline", "normal", "blockSkip", 27},
    {"inline", "normal", "br", 28},
    {"inline", "normal", "code", 29},
    {"inline", "normal", "del", 12},
    {"inline", "normal", "delLDelim", 12},
    {"inline", "normal", "delRDelim", 12},
    {"inline", "normal", "emStrongLDelim", 30},
    {"inline", "normal", "emStrongRDelimAst", 31},
    {"inline", "normal", "emStrongRDelimUnd", 32},
    {"inline", "normal", "escape", 33},
    {"inline", "normal", "link", 34},
    {"inline", "normal", "nolink", 35},
    {"inline", "normal", "punctuation", 36},
    {"inline", "normal", "reflink", 37},
    {"inline", "normal", "reflinkSearch", 38},
    {"inline", "normal", "tag", 39},
    {"inline", "normal", "text", 40},
    {"inline", "normal", "url", 12},
    {"inline", "gfm", "_backpedal", 41},
    {"inline", "gfm", "anyPunctuation", 24},
    {"inline", "gfm", "anyPunctuationOutsideCode", 25},
    {"inline", "gfm", "autolink", 26},
    {"inline", "gfm", "blockSkip", 27},
    {"inline", "gfm", "br", 28},
    {"inline", "gfm", "code", 29},
    {"inline", "gfm", "del", 42},
    {"inline", "gfm", "delLDelim", 43},
    {"inline", "gfm", "delRDelim", 44},
    {"inline", "gfm", "emStrongLDelim", 45},
    {"inline", "gfm", "emStrongRDelimAst", 46},
    {"inline", "gfm", "emStrongRDelimUnd", 32},
    {"inline", "gfm", "escape", 33},
    {"inline", "gfm", "link", 34},
    {"inline", "gfm", "nolink", 35},
    {"inline", "gfm", "punctuation", 36},
    {"inline", "gfm", "reflink", 37},
    {"inline", "gfm", "reflinkSearch", 38},
    {"inline", "gfm", "tag", 39},
    {"inline", "gfm", "text", 47},
    {"inline", "gfm", "url", 48},
    {"inline", "breaks", "_backpedal", 41},
    {"inline", "breaks", "anyPunctuation", 24},
    {"inline", "breaks", "anyPunctuationOutsideCode", 25},
    {"inline", "breaks", "autolink", 26},
    {"inline", "breaks", "blockSkip", 27},
    {"inline", "breaks", "br", 49},
    {"inline", "breaks", "code", 29},
    {"inline", "breaks", "del", 42},
    {"inline", "breaks", "delLDelim", 43},
    {"inline", "breaks", "delRDelim", 44},
    {"inline", "breaks", "emStrongLDelim", 45},
    {"inline", "breaks", "emStrongRDelimAst", 46},
    {"inline", "breaks", "emStrongRDelimUnd", 32},
    {"inline", "breaks", "escape", 33},
    {"inline", "breaks", "link", 34},
    {"inline", "breaks", "nolink", 35},
    {"inline", "breaks", "punctuation", 36},
    {"inline", "breaks", "reflink", 37},
    {"inline", "breaks", "reflinkSearch", 38},
    {"inline", "breaks", "tag", 39},
    {"inline", "breaks", "text", 50},
    {"inline", "breaks", "url", 48},
    {"inline", "pedantic", "_backpedal", 12},
    {"inline", "pedantic", "anyPunctuation", 24},
    {"inline", "pedantic", "anyPunctuationOutsideCode", 25},
    {"inline", "pedantic", "autolink", 26},
    {"inline", "pedantic", "blockSkip", 27},
    {"inline", "pedantic", "br", 28},
    {"inline", "pedantic", "code", 29},
    {"inline", "pedantic", "del", 12},
    {"inline", "pedantic", "delLDelim", 12},
    {"inline", "pedantic", "delRDelim", 12},
    {"inline", "pedantic", "emStrongLDelim", 51},
    {"inline", "pedantic", "emStrongRDelimAst", 52},
    {"inline", "pedantic", "emStrongRDelimUnd", 53},
    {"inline", "pedantic", "escape", 33},
    {"inline", "pedantic", "link", 54},
    {"inline", "pedantic", "nolink", 35},
    {"inline", "pedantic", "punctuation", 36},
    {"inline", "pedantic", "reflink", 55},
    {"inline", "pedantic", "reflinkSearch", 38},
    {"inline", "pedantic", "tag", 39},
    {"inline", "pedantic", "text", 40},
    {"inline", "pedantic", "url", 12},
};

/* Tokenizer.rules.other includes parameterized list and indentation rules.
 * A factory stores the text before and after its one argument. */
static const struct {
  const char *name, *source, *suffix, *flags;
} tokenizerRules[] = {
    {"codeRemoveIndent", "^(?: {0,3}\\t| {1,4})", "", "gm"},
    {"listInterruptsParagraph", "^ {0,3}(?:[*+-]|0{0,8}1[.)])[ \\t]+[^ \\t\\n]", "",
     ""},
    {"outputLinkReplace", "\\\\([\\[\\]])", "", "g"},
    {"indentCodeCompensation", "^( {1,3})(?:`{3}|~{3})", "", ""},
    {"beginningSpace", "^[ \\t]{1,3}", "", ""},
    {"endingHash", "#$", "", ""},
    {"startingSpaceChar", "^ ", "", ""},
    {"endingSpaceChar", " $", "", ""},
    {"endingSpaceTabChar", "[ \\t]$", "", ""},
    {"nonSpaceChar", "[^ ]", "", ""},
    {"newLineCharGlobal", "\\n", "", "g"},
    {"tabCharGlobal", "\\t", "", "g"},
    {"leadingSpaceTab", "^[ \\t]+", "", ""},
    {"multipleSpaceGlobal", "\\s+", "", "g"},
    {"multipleSpaceTabGlobal", "[ \\t\\r\\n]+", "", "g"},
    {"blankLine", "^[ \\t]*$", "", ""},
    {"doubleBlankLine", "\\n[ \\t]*\\n[ \\t]*$", "", ""},
    {"textIndentedContinuation", "^(?:\\n(?: {4}| {0,3}\\t)[ \\t]*[^ \\t\\n][^\\n]*)+",
     "", ""},
    {"blockquoteStart", "^ {0,3}>", "", ""},
    {"blockquoteSetextReplace", "\\n {0,3}((?:=+|-+)[ \\t]*)(?=\\n|$)", "", "g"},
    {"blockquoteSetextReplace2", "^ {0,3}>[ \\t]?", "", "gm"},
    {"blockquoteMarkerWhitespace", "^( {0,3}>)(\\t[ \\t]*)", "", "gm"},
    {"blockquoteFenceOpen", "^ {0,3}(`{3,}(?=[^`]*$)|~{3,})", "", ""},
    {"blockquoteFenceClose", "^ {0,3}(`{3,}|~{3,})[ \\t]*$", "", ""},
    {"blockquoteListItemStart", "^ {0,3}(?:[*+-]|\\d{1,9}[.)])(?:[ \\t]|$)", "", ""},
    {"nestedBlockMarker", "^ {0,3}(?:(?:[*+-]|\\d{1,9}[.)])(?: |$)|> ?)", "", ""},
    {"listSetextUnderline", "^ {0,3}(?:=+|-+)[ \\t]*$", "", ""},
    {"listReplaceNesting", "^ {1,4}(?=( {4})*[^ ])", "", "g"},
    {"listIsTask", "^\\[[ xX]\\][ \\t]+\\S", "", ""},
    {"listReplaceTask", "^\\[[ xX]\\][ \\t]+", "", ""},
    {"listTaskCheckbox", "\\[[ xX]\\]", "", ""},
    {"anyLine", "\\n.*\\n", "", ""},
    {"hrefBrackets", "^<(.*)>$", "", ""},
    {"tableHeader",
     "^ *([^\\n ].*)\\n {0,3}((?:\\| *)?:?-+:? *(?:\\| *:?-+:? *)*(?:\\| *)?)(?:\\n|$)",
     "", ""},
    {"tableDelimiter", "[:|]", "", ""},
    {"tableContent", "[^ \\t\\r\\n]", "", ""},
    {"tableAlignChars", "^\\||\\| *$", "", "g"},
    {"tableRowBlankLine", "\\n[ \\t]*$", "", ""},
    {"tableAlignRight", "^ *-+: *$", "", ""},
    {"tableAlignCenter", "^ *:-+: *$", "", ""},
    {"tableAlignLeft", "^ *:-+ *$", "", ""},
    {"startATag", "^<a ", "", "i"},
    {"endATag", "^<\\/a>", "", "i"},
    {"startPreScriptTag", "^<(pre|code|kbd|script)(\\s|>)", "", "i"},
    {"endPreScriptTag", "^<\\/(pre|code|kbd|script)(\\s|>)", "", "i"},
    {"startAngleBracket", "^<", "", ""},
    {"endAngleBracket", ">$", "", ""},
    {"pedanticHrefTitle", "^([^'\"]*[^\\s])\\s+(['\"])(.*)\\2", "", ""},
    {"unicodeAlphaNumeric", "[\\p{L}\\p{N}]", "", "u"},
    {"numericCharacterReference", "&#(?:(\\d{1,7})|[Xx]([A-Fa-f0-9]{1,6}));", "", ""},
    {"numericCharacterReferenceOrAmpersand",
     "&#(?:(\\d{1,7})|[Xx]([A-Fa-f0-9]{1,6}));|&(?!(#\\d{1,7}|#[Xx][a-fA-F0-9]{1,6}|"
     "\\w+);)",
     "", "g"},
    {"escapeTest", "[&<>\"']", "", ""},
    {"escapeReplace", "[&<>\"']", "", "g"},
    {"escapeTestNoEncode", "[<>\"']|&(?!(#\\d{1,7}|#[Xx][a-fA-F0-9]{1,6}|\\w+);)", "",
     ""},
    {"escapeReplaceNoEncode", "[<>\"']|&(?!(#\\d{1,7}|#[Xx][a-fA-F0-9]{1,6}|\\w+);)",
     "", "g"},
    {"caret", "(^|[^\\[])\\^", "", "g"},
    {"percentDecode", "%25", "", "g"},
    {"findPipe", "\\|", "", "g"},
    {"splitPipe", " \\|", "", ""},
    {"slashPipe", "\\\\\\|", "", "g"},
    {"carriageReturn", "\\r\\n|\\r", "", "g"},
    {"spaceLine", "^ +$", "", "gm"},
    {"notSpaceStart", "^\\S*", "", ""},
    {"endingNewline", "\\n$", "", ""},
    {"listItemRegex", "^( {0,3}", ")((?:[\t ][^\\n]*)?(?:\\n|$))", ""},
    {"nextBulletRegex", "^ {0,", "}(?:[*+-]|\\d{1,9}[.)])((?:[ \t][^\\n]*)?(?:\\n|$))",
     ""},
    {"hrRegex", "^ {0,",
     "}((?:-[ \t]*){3,}|(?:_[ \t]*){3,}|(?:\\*[ \t]*){3,})(?:\\n+|$)", ""},
    {"fencesBeginRegex", "^ {0,", "}(?:`{3,}(?=[^`\\n]*(?:\\n|$))|~~~)", ""},
    {"headingBeginRegex", "^ {0,", "}#{1,6}(?:[ \\t\\n]|$)", ""},
    {"pedanticHeadingBeginRegex", "^ {0,", "}#", ""},
    {"htmlBeginRegex", "^ {0,",
     "}(?:<\\/"
     "?(?:address|article|aside|base|basefont|blockquote|body|caption|center|col|"
     "colgroup|dd|details|dialog|dir|div|dl|dt|fieldset|figcaption|figure|footer|form|"
     "frame|frameset|h[1-6]|head|header|hr|html|iframe|legend|li|link|main|menu|"
     "menuitem|meta|nav|noframes|ol|optgroup|option|p|param|search|section|summary|"
     "table|tbody|td|tfoot|th|thead|title|tr|track|ul)(?:[ "
     "\\t]+|\\n|$|\\/"
     "?>)|<(?:(?:script|pre|style|textarea)(?:[\\s>]|$)|!--)|<\\?|<![A-Za-z]|<!\\["
     "CDATA\\[)",
     "i"},
    {"blockquoteBeginRegex", "^ {0,", "}>", ""},
    {"nestedContainerMarkers", "^(?: {0,3}(?:(?:[*+-]|\\d{1,9}[.)])[ \\t]+|>[ \\t]?))+",
     "", ""},
    {"listTextInterrupt",
     "^(?:[><]|#{1,6}(?:[ \\t]|$)|```|~~~|(?:[*+-]|\\d{1,9}[.)])(?:[ "
     "\\t]|$)|(?:=+|-+)[ \\t]*$|(?:[-*_][ \\t]*){3,}$)|\\|",
     "", ""},
};
