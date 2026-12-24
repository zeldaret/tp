import { useMemo, useState } from "react";
import { useBridgeQuery } from "@getcreact/creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TMapCutscene, TMapCutscenes } from "@/types/mapLoader";
import { matchesSearch } from "@/utils/mapLoader/matchesSearch";

const noCutscenes: TMapCutscene[] = [];

export function useMapCutscenes(): TMapCutscenes {
  const bridge = useAppBridge();
  const cutscenesQuery = useBridgeQuery(bridge, EBridgeQuery.MapCutscenes);
  const cutscenes = cutscenesQuery.data ?? noCutscenes;
  const [query, setQuery] = useState("");
  const [picked, setPicked] = useState<TMapCutscene | null>(null);

  const list = useMemo(
    () => cutscenes.filter((cutscene) => matchesSearch(query, [cutscene.label, cutscene.event, cutscene.stage, cutscene.stageName, cutscene.roomName])),
    [cutscenes, query],
  );
  const selected = (picked && list.includes(picked) ? picked : list[0]) ?? null;

  return {
    query,
    list,
    selected,
    setQuery,
    select: setPicked,
    play: () => {
      if (selected) bridge.dispatch({ type: EDispatchType.MapCutscene, event: selected.event, stage: selected.stage });
    },
  };
}
