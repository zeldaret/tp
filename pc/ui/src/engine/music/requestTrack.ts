import type { ETrack } from "@/types/bridge";
import type { TMusicOptions, TMusicPlayer } from "@/types/music";
import { openTrack } from "./openTrack";
import { releaseTrack } from "./releaseTrack";

export function requestTrack(player: TMusicPlayer, track: ETrack, { delayMs = 0, startMs = 0, fadeMs }: TMusicOptions = {}): () => void {
  const state = player.tracks.get(track) ?? openTrack(player, track, delayMs, startMs);
  clearTimeout(state.releaseTimer);
  state.owners += 1;
  state.fadeMs = fadeMs;

  return () => releaseTrack(player, track, state);
}
