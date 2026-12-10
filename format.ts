import { native } from "ziran/host";

// Substitute the integer placeholders used by translated count labels.
export const filled: (template: string, first: number, second?: number) => string =
  native("text.filled");
