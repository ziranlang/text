import { native } from "ziran/host";

// Join string fragments in order without a separator.
export const concat: (parts: string[]) => string = native("text.concat");
