import { native } from "ziran/host";

export const trim: (text: string) => string = native("text.trim");

export const equalIgnoringCase: (a: string, b: string) => boolean = native(
  "text.equalIgnoringCase"
);

export const integer: (text: string) => number = native("text.integer");
