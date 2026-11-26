import type { TMapCategory, TMapStage } from "@/types/mapLoader";

export const allCategory = "All";

export function stageCategories(stages: readonly TMapStage[], activeName: string): TMapCategory[] {
  const names = Array.from(new Set(stages.map((stage) => stage.category).filter(Boolean))).sort();

  return [allCategory, ...names].map((name) => ({ name, active: name === activeName }));
}
