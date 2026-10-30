import type { TViewport } from "./engine";
import type { TBox } from "./layout";

export type TLockupAnchor = {
  x: number;
  y: number;
  scale: number;
};

export type TLockupPose = {
  crest: TBox;
  words: TBox;
};

export type TPressStartLayout = {
  u: number;
  screen: TViewport;
  rest: TLockupPose;
  raised: TLockupPose;
  promptTop: number;
  promptFont: number;
  cornerFont: number;
  cornerInset: number;
  cornerBottom: number;
};

export type TTitleParticle = {
  x: number;
  y: number;
  vx: number;
  vy: number;
  size: number;
  opacity: number;
  phase: number;
  emerald: boolean;
};

export type TLockupFrame = {
  crest: TBox;
  words: TBox;
  crestOpacity: number;
  wordsOpacity: number;
};
