import type { TMapState } from "@/types/mapLoader";

export function currentLabel(current: TMapState | null): string {
  if (!current?.stage) return "";

  return `You are in ${current.friendlyStage || current.stage}, room ${current.liveRoom}`;
}
