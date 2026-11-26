import { EDispatchType } from "@/types/bridge";
import type { ETrack } from "@/types/bridge";
import type { TMusicPlayer, TTrackState } from "@/types/music";

export function stopTrack({ bridge, tracks }: TMusicPlayer, track: ETrack, state: TTrackState): void {
  if (tracks.get(track) !== state) return;

  clearTimeout(state.startTimer);
  tracks.delete(track);
  if (state.playing) bridge.dispatch({ type: EDispatchType.AudioStop, track, fadeMs: state.fadeMs });
}
