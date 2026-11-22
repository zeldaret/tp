import { EDispatchType } from "@/types/bridge";
import type { TMusicPlayer } from "@/types/music";

export function stopAllTracks({ bridge, tracks }: TMusicPlayer, fadeMs?: number): void {
  for (const state of tracks.values()) {
    clearTimeout(state.startTimer);
    clearTimeout(state.releaseTimer);
  }
  tracks.clear();
  bridge.dispatch({ type: EDispatchType.AudioStop, fadeMs });
}
