import type { ETrack } from "@/types/bridge";
import type { TMusicPlayer, TTrackState } from "@/types/music";
import { stopTrack } from "./stopTrack";

export function releaseTrack(player: TMusicPlayer, track: ETrack, state: TTrackState): void {
  state.owners -= 1;
  if (state.owners > 0) return;

  state.releaseTimer = setTimeout(() => stopTrack(player, track, state), 0);
}
