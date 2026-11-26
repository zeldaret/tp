import type { TMapState } from "@/types/mapLoader";

export function stageTitle(live: TMapState | null): string {
  if (!live?.stage) return "---";
  if (!live.friendlyStage) return live.stage;

  return `${live.friendlyStage} (${live.stage})`;
}
