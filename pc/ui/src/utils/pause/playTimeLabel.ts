import type { TPlayTime } from "@/types/pause";
import { formatDuration } from "@/utils/format/formatDuration";

export function playTimeLabel(playTime: TPlayTime): string {
  return `Session ${formatDuration(playTime.sessionMinutes)}   ·   Played ${formatDuration(playTime.playedMinutes)}`;
}
