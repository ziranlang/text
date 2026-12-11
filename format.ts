import { zx_text_filled } from "./text.c";

const fill = zx_text_filled as (
  template: string,
  first: number,
  second: number | undefined
) => string;

// Substitute the integer placeholders used by translated count labels.
export const filled = (template: string, first: number, second?: number): string =>
  fill(template, first, second);
