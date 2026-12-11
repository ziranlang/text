import { zx_text_trim, zx_text_equal_ignoring_case, zx_text_integer } from "./text.c";

export const trim = zx_text_trim as (text: string) => string;

export const equalIgnoringCase = zx_text_equal_ignoring_case as (
  a: string,
  b: string
) => boolean;

export const integer = zx_text_integer as (text: string) => number;
