import type { TextFit } from "./fit";

export declare function zx_text_trim(text: string): string;

export declare function zx_text_equal_ignoring_case(a: string, b: string): boolean;

export declare function zx_text_integer(text: string): number;

export declare function zx_text_concat(parts: string[]): string;

export declare function zx_text_choose_fit(
  sizes: number[],
  heights: number[],
  maximum: number
): TextFit;

export declare function zx_text_filled(
  template: string,
  first: number,
  second: number | undefined
): string;

export declare function zx_text_byte_length(text: string): number;

export declare function zx_text_encode_utf8(text: string): number[];

export declare function zx_text_decode_utf8(bytes: number[]): string | undefined;
