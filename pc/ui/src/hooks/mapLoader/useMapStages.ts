import { useMemo, useState } from "react";
import { useBridgeQuery } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery } from "@/types/bridge";
import type { TMapStage, TMapStages, TMapState } from "@/types/mapLoader";
import { allCategory, stageCategories } from "@/utils/mapLoader/stageCategories";
import { filterStages } from "@/utils/mapLoader/filterStages";

const noStages: TMapStage[] = [];

export function useMapStages(live: TMapState | null): TMapStages {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.MapStages);
  const stages = query.data ?? noStages;
  const [category, setCategory] = useState(allCategory);
  const [search, setSearch] = useState("");
  const [pickedId, setPickedId] = useState<string | null>(null);

  const categories = useMemo(() => stageCategories(stages, category), [stages, category]);
  const list = useMemo(() => filterStages(stages, category, search), [stages, category, search]);
  const selectedId = pickedId ?? live?.stage;
  const selected = stages.find((stage) => stage.id === selectedId) ?? list[0] ?? null;

  return {
    categories,
    query: search,
    list,
    selected,
    selectCategory: (next) => setCategory(next.name),
    setQuery: setSearch,
    select: (stage) => setPickedId(stage.id),
  };
}
