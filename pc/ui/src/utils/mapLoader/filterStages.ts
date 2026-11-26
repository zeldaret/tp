import type { TMapStage } from "@/types/mapLoader";
import { allCategory } from "./stageCategories";

export function filterStages(stages: readonly TMapStage[], category: string, query: string): TMapStage[] {
  const search = query.trim().toLowerCase();

  return stages.filter((stage) => {
    if (category !== allCategory && stage.category !== category) return false;
    if (!search) return true;

    return stage.name.toLowerCase().includes(search) || stage.id.toLowerCase().includes(search);
  });
}
