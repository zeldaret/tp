import type { ETrack, TBridge } from "./bridge";

export type TMusicOptions = {
  delayMs?: number;
  startMs?: number;
  fadeMs?: number;
};

export type TMusicRequest = TMusicOptions & {
  enabled?: boolean;
};

export type TMusic = {
  request: (track: ETrack, options?: TMusicOptions) => () => void;
  stopAll: (fadeMs?: number) => void;
};

export type TTrackState = {
  owners: number;
  playing: boolean;
  fadeMs?: number;
  startTimer?: ReturnType<typeof setTimeout>;
  releaseTimer?: ReturnType<typeof setTimeout>;
};

export type TMusicPlayer = {
  bridge: TBridge;
  tracks: Map<ETrack, TTrackState>;
};
