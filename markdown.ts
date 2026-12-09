import { concat } from "./concat";

type SpanStyle =
  "plain" | "strong" | "emphasis" | "code" | "link" | "strike" | "strong-emphasis";

export type MarkdownSpan = { text: string; style: SpanStyle; image?: boolean };
export type MarkdownLine = {
  // Source between LF separators, including a CR in CRLF input.
  text: string;
  kind:
    | "paragraph"
    | "heading"
    | "quote"
    | "bullet"
    | "ordered"
    | "code"
    | "rule"
    | "blank";
  level: number; // Heading depth, or zero.
  marker: string; // Block syntax omitted from the preview spans.
  spans: MarkdownSpan[];
};

// The original preview bounds the emphasis runs and links on each line.
const MAX_RUNS = 64;
const MAX_LINKS = 16;

type Delimiter = {
  start: number;
  end: number;
  marker: string;
  canOpen: boolean;
  canClose: boolean;
  available: number;
  opening: number;
  closing: number;
  strongOpened: number;
  strongClosed: number;
  emphasisOpened: number;
  emphasisClosed: number;
};

type InlineToken = {
  start: number;
  end: number;
  from: number;
  to: number;
  kind: "image" | "link" | "code";
};

function blank(char: string): boolean {
  return char === " " || char === "\t";
}

function punctuation(code: number): boolean {
  return (
    (code >= 33 && code <= 47) ||
    (code >= 58 && code <= 64) ||
    (code >= 91 && code <= 96) ||
    (code >= 123 && code <= 126)
  );
}

function escapedPair(text: string, at: number, end: number): boolean {
  return (
    text.charAt(at) === "\\" && at + 1 < end && punctuation(text.charCodeAt(at + 1))
  );
}

function skipBlanks(text: string, at: number, end: number): number {
  while (at < end && blank(text.charAt(at))) {
    at++;
  }
  return at;
}

function runEnd(text: string, at: number, end: number, marker: string): number {
  while (at < end && text.charAt(at) === marker) {
    at++;
  }
  return at;
}

function unescapePunctuation(text: string, start: number, end: number): string {
  const parts: string[] = [];
  let from = start;
  for (let at = start; at < end; at++) {
    if (escapedPair(text, at, end)) {
      parts.push(text.slice(from, at));
      from = ++at;
    }
  }
  if (parts.length === 0) {
    return text.slice(start, end);
  }
  parts.push(text.slice(from, end));
  return concat(parts);
}

function delimiter(
  text: string,
  start: number,
  end: number,
  from: number,
  to: number
): Delimiter {
  const marker = text.charAt(start);
  const beforeSpace = start === from || blank(text.charAt(start - 1));
  const afterSpace = end === to || blank(text.charAt(end));
  const beforePunctuation = !beforeSpace && punctuation(text.charCodeAt(start - 1));
  const afterPunctuation = !afterSpace && punctuation(text.charCodeAt(end));
  const left = !afterSpace && (!afterPunctuation || beforeSpace || beforePunctuation);
  const right = !beforeSpace && (!beforePunctuation || afterSpace || afterPunctuation);
  return {
    start,
    end,
    marker,
    canOpen: left && (marker === "*" || !right || beforePunctuation),
    canClose: right && (marker === "*" || !left || afterPunctuation),
    available: end - start,
    opening: 0,
    closing: 0,
    strongOpened: 0,
    strongClosed: 0,
    emphasisOpened: 0,
    emphasisClosed: 0
  };
}

function pairDelimiters(runs: Delimiter[]): void {
  for (let i = 0; i < runs.length; i++) {
    const closer = runs[i];
    if (!closer.canClose) {
      continue;
    }
    let j = i - 1;
    while (closer.available > 0 && j >= 0) {
      const opener = runs[j];
      const openLength = opener.end - opener.start;
      const closeLength = closer.end - closer.start;
      // CommonMark's rule of three for runs that can open and close.
      const blocked =
        (opener.canClose || closer.canOpen) &&
        (openLength + closeLength) % 3 === 0 &&
        openLength % 3 !== 0;
      if (
        !opener.canOpen ||
        opener.available === 0 ||
        opener.marker !== closer.marker ||
        blocked
      ) {
        j--;
        continue;
      }
      for (let between = j + 1; between < i; between++) {
        runs[between].canOpen = false;
      }
      // A pair of marks adds strong emphasis, and a leftover mark adds emphasis.
      const matched = Math.min(opener.available, closer.available);
      const strong = Math.floor(matched / 2);
      const emphasis = matched % 2;
      opener.available -= matched;
      closer.available -= matched;
      opener.opening += matched;
      closer.closing += matched;
      opener.strongOpened += strong;
      closer.strongClosed += strong;
      opener.emphasisOpened += emphasis;
      closer.emphasisClosed += emphasis;
      j--;
    }
  }
}

function linkAt(text: string, start: number, end: number): InlineToken | undefined {
  const image = text.charAt(start) === "!";
  const from = start + (image ? 2 : 1);
  let to = from;
  while (to < end && text.charAt(to) !== "]" && text.charAt(to) !== "[") {
    to += escapedPair(text, to, end) ? 2 : 1;
  }
  if (text.charAt(to) !== "]" || to + 1 >= end || text.charAt(to + 1) !== "(") {
    return undefined;
  }
  let close = to + 2;
  while (close < end && text.charAt(close) !== ")" && !blank(text.charAt(close))) {
    close++;
  }
  if (close >= end || close === to + 2 || text.charAt(close) !== ")") {
    return undefined;
  }
  return { start, end: close + 1, from, to, kind: image ? "image" : "link" };
}

function codeAt(
  text: string,
  start: number,
  from: number,
  end: number
): InlineToken | undefined {
  let at = from;
  while (at < end) {
    if (text.charAt(at) !== "`") {
      at++;
      continue;
    }
    const close = runEnd(text, at, end, "`");
    if (close - at === from - start) {
      return { start, end: close, from, to: at, kind: "code" };
    }
    at = close;
  }
  return undefined;
}

function styled(strong: number, emphasis: number, base: SpanStyle): SpanStyle {
  if (strong > 0) {
    return emphasis > 0 ? "strong-emphasis" : "strong";
  }
  return emphasis > 0 ? "emphasis" : base;
}

function inlineSpans(
  text: string,
  from: number,
  to: number,
  base: SpanStyle,
  strong: number,
  emphasis: number,
  allowLinks: boolean
): MarkdownSpan[] {
  const runs: Delimiter[] = [];
  const tokens: InlineToken[] = [];
  let links = 0;
  let linkAttempts = 0;
  let codeAttempts = 0;
  let at = from;
  while (at < to) {
    if (escapedPair(text, at, to)) {
      at += 2;
      continue;
    }
    const marker = text.charAt(at);
    let token: InlineToken | undefined;
    let end = at + 1;
    if (marker === "`") {
      end = runEnd(text, at, to, marker);
      if (codeAttempts < MAX_RUNS) {
        codeAttempts++;
        token = codeAt(text, at, end, to);
      }
    } else if (
      allowLinks &&
      links < MAX_LINKS &&
      linkAttempts < MAX_RUNS &&
      (marker === "[" || (marker === "!" && text.charAt(at + 1) === "["))
    ) {
      linkAttempts++;
      token = linkAt(text, at, to);
      if (token) {
        links++;
      }
    } else if (marker === "*" || marker === "_") {
      end = runEnd(text, at, to, marker);
      if (runs.length === MAX_RUNS) {
        return [{ text: text.slice(from, to), style: styled(strong, emphasis, base) }];
      }
      runs.push(delimiter(text, at, end, from, to));
    }
    if (token) {
      tokens.push(token);
      end = token.end;
    }
    at = end;
  }

  pairDelimiters(runs);
  const spans: MarkdownSpan[] = [];
  let runIndex = 0;
  let tokenIndex = 0;
  let start = from;
  // Emit successive source ranges, omitting only matched syntax from the preview.
  while (runIndex < runs.length || tokenIndex < tokens.length) {
    const nextRun =
      runIndex < runs.length &&
      (tokenIndex === tokens.length || runs[runIndex].start < tokens[tokenIndex].start);
    if (nextRun && runs[runIndex].opening === 0 && runs[runIndex].closing === 0) {
      runIndex++;
      continue;
    }
    const end = nextRun ? runs[runIndex].start : tokens[tokenIndex].start;
    const style: SpanStyle = styled(strong, emphasis, base);
    if (start < end) {
      spans.push({ text: unescapePunctuation(text, start, end), style: style });
    }
    if (nextRun) {
      const run = runs[runIndex];
      strong -= run.strongClosed;
      emphasis -= run.emphasisClosed;
      if (run.available > 0) {
        spans.push({
          text: text.slice(run.start + run.closing, run.end - run.opening),
          style: styled(strong, emphasis, base)
        });
      }
      strong += run.strongOpened;
      emphasis += run.emphasisOpened;
      start = run.end;
      runIndex++;
    } else {
      const token = tokens[tokenIndex];
      if (token.kind === "link") {
        const label = inlineSpans(
          text,
          token.from,
          token.to,
          "link",
          strong,
          emphasis,
          false
        );
        for (let i = 0; i < label.length; i++) {
          spans.push(label[i]);
        }
      } else if (token.kind === "image") {
        spans.push({ text: text.slice(token.start, token.end), style, image: true });
      } else {
        spans.push({ text: text.slice(token.from, token.to), style: "code" });
      }
      start = token.end;
      tokenIndex++;
    }
  }
  if (start < to) {
    spans.push({
      text: unescapePunctuation(text, start, to),
      style: styled(strong, emphasis, base)
    });
  }
  return spans;
}

function headingEnd(text: string, start: number, end: number): number {
  let tail = end;
  while (tail > start && blank(text.charAt(tail - 1))) {
    tail--;
  }
  const after = tail;
  while (tail > start && text.charAt(tail - 1) === "#") {
    tail--;
  }
  if (tail === after || (tail > start && !blank(text.charAt(tail - 1)))) {
    return end;
  }
  while (tail > start && blank(text.charAt(tail - 1))) {
    tail--;
  }
  return tail;
}

function ruleEnd(text: string, from: number, end: number, marker: string): number {
  let count = 0;
  let last = from;
  for (let at = from; at < end; at++) {
    const char = text.charAt(at);
    if (char === marker) {
      count++;
      last = at + 1;
    } else if (!blank(char)) {
      return from;
    }
  }
  return count >= 3 ? last : from;
}

function listEnd(text: string, from: number, end: number): number {
  const marker = text.charAt(from);
  let at = from + 1;
  if (marker !== "-" && marker !== "*" && marker !== "+") {
    at = from;
    while (
      at < end &&
      at - from < 10 &&
      text.charCodeAt(at) >= 48 &&
      text.charCodeAt(at) <= 57
    ) {
      at++;
    }
    if (
      at === from ||
      at - from > 9 ||
      (text.charAt(at) !== "." && text.charAt(at) !== ")")
    ) {
      return from;
    }
    at++;
  }
  return at === end || blank(text.charAt(at)) ? at : from;
}

function previewLine(line: MarkdownLine, start: number, end: number): void {
  const text = line.text;
  let from = start;
  let to = end;
  const first = text.charAt(start);
  if (first === "#") {
    const after = runEnd(text, start, end, first);
    if (after - start <= 6 && (after === end || blank(text.charAt(after)))) {
      line.kind = "heading";
      line.level = after - start;
      line.marker = text.slice(start, after);
      from = skipBlanks(text, after, end);
      to = headingEnd(text, from, end);
    }
  } else if (first === ">") {
    line.kind = "quote";
    line.marker = first;
    from = start + 1;
    if (from < end && blank(text.charAt(from))) {
      from++;
    }
  } else {
    if (first === "-" || first === "*" || first === "_") {
      const after = ruleEnd(text, start, end, first);
      if (after !== start) {
        line.kind = "rule";
        line.marker = text.slice(start, after);
        return;
      }
    }
    const after = listEnd(text, start, end);
    if (after !== start) {
      line.kind =
        first === "-" || first === "*" || first === "+" ? "bullet" : "ordered";
      line.marker = text.slice(start, after);
      from = skipBlanks(text, after, end);
    }
  }
  if (line.kind === "paragraph") {
    from = 0;
  }
  line.spans = inlineSpans(text, from, to, "plain", 0, 0, true);
}

export type MarkdownCursor = {
  offset: number;
  fence: string;
  width: number;
  indent: number;
};

type MarkdownStep = { line: MarkdownLine; next: MarkdownCursor | undefined };

// Read only the next physical line, carrying fenced code state across view pages.
export function markdownNext(text: string, cursor?: MarkdownCursor): MarkdownStep {
  const from = cursor === undefined ? 0 : cursor.offset;
  let fence = cursor === undefined ? "" : cursor.fence;
  let width = cursor === undefined ? 0 : cursor.width;
  let indent = cursor === undefined ? 0 : cursor.indent;
  const separator = text.indexOf("\n", from);
  const source = text.slice(from, separator < 0 ? text.length : separator);
  const line: MarkdownLine = {
    text: source,
    kind: "paragraph",
    level: 0,
    marker: "",
    spans: []
  };
  let end = source.length;
  if (separator >= 0 && source.charAt(end - 1) === "\r") {
    end--;
  }
  const start = skipBlanks(source, 0, end);
  const spaces = runEnd(source, 0, end, " ");
  const first = source.charAt(start);
  const fenceStart = start === spaces && start <= 3 && (first === "`" || first === "~");
  const after = fenceStart ? runEnd(source, start, end, first) : start;
  const length = after - start;
  if (fence !== "") {
    line.kind = "code";
    if (first === fence && length >= width && skipBlanks(source, after, end) === end) {
      line.marker = source.slice(start, after);
      fence = "";
    } else if (end > 0) {
      const value = source.slice(Math.min(spaces, indent), end);
      if (value !== "") {
        line.spans.push({ text: value, style: "code" });
      }
    }
  } else if (
    length >= 3 &&
    (first === "~" || source.slice(after, end).indexOf("`") < 0)
  ) {
    line.kind = "code";
    line.marker = source.slice(start, after);
    fence = first;
    width = length;
    indent = start;
  } else if (start === end) {
    line.kind = "blank";
  } else if (spaces >= 4 || source.charAt(spaces) === "\t") {
    line.kind = "code";
    const afterIndent = spaces >= 4 ? 4 : spaces + 1;
    line.spans.push({ text: source.slice(afterIndent, end), style: "code" });
  } else {
    previewLine(line, start, end);
  }
  const next =
    separator < 0 ? undefined : { offset: separator + 1, fence, width, indent };
  return { line, next };
}

export function markdownLines(text: string): MarkdownLine[] {
  const lines: MarkdownLine[] = [];
  let step = markdownNext(text);
  for (;;) {
    lines.push(step.line);
    if (step.next === undefined) {
      return lines;
    }
    step = markdownNext(text, step.next);
  }
}
