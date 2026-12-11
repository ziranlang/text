import { zx_text_choose_fit } from "./text.c";

export interface TextFit {
  size: number;
  height: number;
  naturalHeight: number;
}

// Sizes are nonempty, positive and descending; heights use the same order.
export const chooseTextFit = zx_text_choose_fit as (
  sizes: number[],
  heights: number[],
  maximum: number
) => TextFit;
