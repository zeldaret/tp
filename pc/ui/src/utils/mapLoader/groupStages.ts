import type { TMapStage, TMapStageGroup } from "@/types/mapLoader";

export function groupStages(stages: readonly TMapStage[]): TMapStageGroup[] {
  const groups = new Map<string, TMapStage[]>();
  for (const stage of stages) groups.set(stage.category, [...(groups.get(stage.category) ?? []), stage]);

  return Array.from(groups, ([category, grouped]) => ({ category, stages: grouped })).sort((first, second) =>
    first.category.localeCompare(second.category),
  );
}
