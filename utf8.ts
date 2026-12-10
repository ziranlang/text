import { native } from "ziran/host";

export const byteLength: (text: string) => number = native("text.byteLength");

export const encodeUtf8: (text: string) => number[] = native("text.encodeUtf8");

export const decodeUtf8: (bytes: number[]) => string | undefined =
  native("text.decodeUtf8");
