export interface HtmlNode {
  kind: "text" | "element";
  text?: string;
  tag?: string;
  attributes?: Record<string, string>;
  children?: HtmlNode[];
}

export interface HtmlFragment {
  children: HtmlNode[];
}
