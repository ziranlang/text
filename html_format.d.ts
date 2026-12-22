// Generated from the ZX01 image descriptor table.
export interface HtmlFragment {
  children: HtmlNode[];
}

export interface HtmlNode {
  kind: "text" | "element";
  text?: string;
  tag?: string;
  attributes?: Record<string, string>;
  children?: HtmlNode[];
}

export declare function parseFragment(arg0: string): HtmlFragment;
