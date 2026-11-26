import { EDispatchType } from "@/types/bridge";
import type { ETrack } from "@/types/bridge";
import type { TMusicPlayer, TTrackState } from "@/types/music";

export function openTrack({ bridge, tracks }: TMusicPlayer, track: ETrack, delayMs: number, startMs: number): TTrackState {
  const state: TTrackState = { owners: 0, playing: false };
  state.startTimer = setTimeout(() => {
    state.playing = true;
    bridge.dispatch({ type: EDispatchType.AudioPlay, track, startMs });
  }, delayMs);
  tracks.set(track, state);

  return state;
}
