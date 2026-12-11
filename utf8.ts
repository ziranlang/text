import {
  zx_text_byte_length,
  zx_text_encode_utf8,
  zx_text_decode_utf8
} from "./text.c";

export const byteLength = zx_text_byte_length as (text: string) => number;

export const encodeUtf8 = zx_text_encode_utf8 as (text: string) => number[];

export const decodeUtf8 = zx_text_decode_utf8 as (
  bytes: number[]
) => string | undefined;
