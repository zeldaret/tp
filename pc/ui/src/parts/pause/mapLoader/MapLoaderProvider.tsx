import type { ReactNode } from "react";
import { useBridgeQuery } from "@getcreact/creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery } from "@/types/bridge";
import { MapLoaderContext } from "@/hooks/mapLoader/useMapLoader";
import { useMapStages } from "@/hooks/mapLoader/useMapStages";
import { useMapRooms } from "@/hooks/mapLoader/useMapRooms";
import { useMapCutscenes } from "@/hooks/mapLoader/useMapCutscenes";

export interface IMapLoaderProviderProps {
  children: ReactNode;
}

export function MapLoaderProvider({ children }: IMapLoaderProviderProps) {
  const bridge = useAppBridge();
  const current = useBridgeQuery(bridge, EBridgeQuery.MapState).data ?? null;
  const stages = useMapStages(current);
  const rooms = useMapRooms(stages.selected);
  const cutscenes = useMapCutscenes();

  return <MapLoaderContext.Provider value={{ current, stages, rooms, cutscenes }}>{children}</MapLoaderContext.Provider>;
}
