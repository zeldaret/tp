import { useMemo, useState } from "react";
import { useBridgeQuery } from "@getcreact/creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery } from "@/types/bridge";
import type { TMapStage, TMapStages, TMapState } from "@/types/mapLoader";
import { groupStages } from "@/utils/mapLoader/groupStages";
import { matchesSearch } from "@/utils/mapLoader/matchesSearch";

const noStages: TMapStage[] = [];

export function useMapStages(current: TMapState | null): TMapStages {
  const bridge = useAppBridge();
  const stagesQuery = useBridgeQuery(bridge, EBridgeQuery.MapStages);
  const stages = stagesQuery.data ?? noStages;
  const [query, setQuery] = useState("");
  const [pickedId, setPickedId] = useState<string | null>(null);

  const list = useMemo(() => stages.filter((stage) => matchesSearch(query, [stage.id, stage.name])), [stages, query]);
  const groups = useMemo(() => groupStages(list), [list]);
  const selectedId = pickedId ?? current?.stage;
  const selected = stages.find((stage) => stage.id === selectedId) ?? list[0] ?? null;

  return {
    query,
    groups,
    count: list.length,
    selected,
    setQuery,
    select: (stage) => setPickedId(stage.id),
  };
}
