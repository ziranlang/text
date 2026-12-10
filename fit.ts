import { native } from "ziran/host";

export interface TextFit {
  size: number;
  height: number;
  naturalHeight: number;
}

// Sizes are nonempty, positive and descending; heights use the same order.
export const chooseTextFit: (
  sizes: number[],
  heights: number[],
  maximum: number
) => TextFit = native("text.chooseTextFit");
