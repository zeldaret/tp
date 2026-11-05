import type {TBox} from "@/types/layout";
import type {TLockupFrame, TPressStartLayout} from "@/types/pressStart";
import {mix} from "@/utils/math/mix";
import {mixBox} from "@/utils/math/mixBox";
import {phase} from "@/utils/math/phase";

const RAISE_CREST_FADE_START = 0.6;
const RAISE_WORDS_FADE_END = 0.45;
const LOWER_CREST_FADE_END = 0.3;
const LOWER_WORDS_FADE_START = 0.4;

function easeOut(t: number): number {
  return 1 - (1 - t) ** 3;
}

export function restingFrame(layout: TPressStartLayout, raised: boolean): TLockupFrame {
  const pose = raised ? layout.raised : layout.rest;
  const opacity = raised ? 0 : 1;

  return {crest: pose.crest, words: pose.words, crestOpacity: opacity, wordsOpacity: opacity};
}

export function flightFrame(from: TLockupFrame, layout: TPressStartLayout, raised: boolean, t: number): TLockupFrame {
  const to = restingFrame(layout, raised);
  const move = easeOut(t);
  const crestFade = raised ? phase(t, RAISE_CREST_FADE_START, 1) : phase(t, 0, LOWER_CREST_FADE_END);
  const wordsFade = raised ? phase(t, 0, RAISE_WORDS_FADE_END) : phase(t, LOWER_WORDS_FADE_START, 1);

  return {
    crest: mixBox(from.crest, to.crest, move),
    words: mixBox(from.words, to.words, move),
    crestOpacity: mix(from.crestOpacity, to.crestOpacity, crestFade),
    wordsOpacity: mix(from.wordsOpacity, to.wordsOpacity, wordsFade),
  };
}

export function flightProps(box: TBox, opacity: number): string {
  return `{"left":${box.left.toFixed(2)},"top":${box.top.toFixed(2)},"width":${box.width.toFixed(2)},"height":${box.height.toFixed(2)},"opacity":${opacity.toFixed(3)}}`;
}
