import { zx_text_concat } from "./text.c";

// Join string fragments in order without a separator.
export const concat = zx_text_concat as (parts: string[]) => string;
