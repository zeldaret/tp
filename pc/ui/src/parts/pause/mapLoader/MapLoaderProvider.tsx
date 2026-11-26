import type { ReactNode } from "react";
import { useBridgeQuery } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery } from "@/types/bridge";
import { MapLoaderContext } from "@/hooks/mapLoader/useMapLoader";
import { useMapStages } from "@/hooks/mapLoader/useMapStages";
import { useMapRooms } from "@/hooks/mapLoader/useMapRooms";
import { useCustomWarp } from "@/hooks/mapLoader/useCustomWarp";

export interface IMapLoaderProviderProps {
  children: ReactNode;
}

export function MapLoaderProvider({ children }: IMapLoaderProviderProps) {
  const bridge = useAppBridge();
  const live = useBridgeQuery(bridge, EBridgeQuery.MapState).data ?? null;
  const stages = useMapStages(live);
  const rooms = useMapRooms(stages.selected);
  const custom = useCustomWarp(stages.selected);

  return <MapLoaderContext.Provider value={{ live, stages, rooms, custom }}>{children}</MapLoaderContext.Provider>;
}
