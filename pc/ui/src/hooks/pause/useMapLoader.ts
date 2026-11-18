import { useCallback, useEffect, useMemo, useState } from "react";
import { useBridgeQuery } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { IMapRoom, IMapScan, IMapStage, IMapState, IMapWarpParams } from "@/types/mapLoader";

export interface IMapLoaderHook {
  state: IMapState | null;
  stages: IMapStage[];
  categories: string[];
  selectedCategory: string;
  setSelectedCategory: (category: string) => void;
  stageQuery: string;
  setStageQuery: (query: string | ((prev: string) => string)) => void;
  filteredStages: IMapStage[];
  selectedStage: IMapStage | null;
  setSelectedStageId: (id: string) => void;
  scan: IMapScan | null;
  scanLoading: boolean;
  selectedRoom: IMapRoom | null;
  setSelectedRoomNo: (roomNo: number) => void;
  selectedLayerNo: number;
  setSelectedLayerNo: (layerNo: number) => void;
  customRoom: number;
  setCustomRoom: (val: number | ((prev: number) => number)) => void;
  customSpawn: number;
  setCustomSpawn: (val: number | ((prev: number) => number)) => void;
  customLayer: number;
  setCustomLayer: (val: number | ((prev: number) => number)) => void;
  warp: (params: Partial<IMapWarpParams>) => void;
  warpToRoom: (room: IMapRoom, layerNo?: number, spawn?: number) => void;
  warpCustom: () => void;
  rescan: () => void;
}

export function useMapLoader(): IMapLoaderHook {
  const bridge = useAppBridge();

  const stateQuery = useBridgeQuery(bridge, EBridgeQuery.MapState);
  const stagesQuery = useBridgeQuery(bridge, EBridgeQuery.MapStages);

  const state = stateQuery.data ?? null;
  const stages = useMemo(() => stagesQuery.data ?? [], [stagesQuery.data]);

  const categories = useMemo(() => {
    const set = new Set<string>();
    for (const stage of stages) {
      if (stage.category) set.add(stage.category);
    }
    const list = Array.from(set);
    list.sort();
    return ["All", ...list];
  }, [stages]);

  const [selectedCategory, setSelectedCategory] = useState<string>("All");
  const [stageQuery, setStageQuery] = useState<string>("");
  const [selectedStageId, setSelectedStageIdState] = useState<string>("");
  const [selectedRoomNo, setSelectedRoomNo] = useState<number>(0);
  const [selectedLayerNo, setSelectedLayerNo] = useState<number>(0);

  const [customRoom, setCustomRoom] = useState<number>(0);
  const [customSpawn, setCustomSpawn] = useState<number>(0);
  const [customLayer, setCustomLayer] = useState<number>(0);

  useEffect(() => {
    if (state?.stage && !selectedStageId) {
      setSelectedStageIdState(state.stage);
    }
  }, [state?.stage, selectedStageId]);

  const filteredStages = useMemo(() => {
    const query = stageQuery.trim().toLowerCase();
    return stages.filter((stage) => {
      if (selectedCategory !== "All" && stage.category !== selectedCategory) return false;
      if (!query) return true;
      return stage.name.toLowerCase().includes(query) || stage.id.toLowerCase().includes(query);
    });
  }, [stages, selectedCategory, stageQuery]);

  const selectedStage = useMemo((): IMapStage | null => {
    return stages.find((stage) => stage.id === selectedStageId) ?? (filteredStages.length > 0 ? (filteredStages[0] ?? null) : null);
  }, [stages, selectedStageId, filteredStages]);

  const scanQuery = useBridgeQuery(
    bridge,
    EBridgeQuery.MapScan,
    useMemo(() => ({ stage: selectedStage?.id ?? "" }), [selectedStage?.id]),
  );

  const scan = scanQuery.data ?? null;
  const scanLoading = scanQuery.status === "pending";

  const selectedRoom = useMemo((): IMapRoom | null => {
    if (!scan?.rooms || scan.rooms.length === 0) return null;
    return scan.rooms.find((room) => room.roomNo === selectedRoomNo) ?? scan.rooms[0] ?? null;
  }, [scan?.rooms, selectedRoomNo]);

  const setSelectedStageId = useCallback((id: string) => {
    setSelectedStageIdState(id);
    setSelectedRoomNo(0);
    setSelectedLayerNo(0);
  }, []);

  const warp = useCallback(
    (params: Partial<IMapWarpParams>) => {
      if (!selectedStage) return;
      const finalParams: IMapWarpParams = {
        stage: params.stage ?? selectedStage.id,
        room: params.room ?? selectedRoomNo,
        spawn: params.spawn ?? 0,
        layer: params.layer ?? (selectedLayerNo >= 0 ? selectedLayerNo : 0),
      };
      bridge.dispatch({
        type: EDispatchType.MapWarp,
        ...finalParams,
      });
    },
    [bridge, selectedStage, selectedRoomNo, selectedLayerNo],
  );

  const warpToRoom = useCallback(
    (room: IMapRoom, layerNo?: number, spawn?: number) => {
      if (!selectedStage) return;
      const targetLayer = layerNo !== undefined ? layerNo : room.forcedLayer >= 0 ? room.forcedLayer : selectedLayerNo;
      const targetSpawn = spawn !== undefined ? spawn : room.defaultSpawn;
      warp({
        stage: selectedStage.id,
        room: room.roomNo,
        spawn: targetSpawn,
        layer: targetLayer >= 0 ? targetLayer : 0,
      });
    },
    [selectedStage, selectedLayerNo, warp],
  );

  const warpCustom = useCallback(() => {
    if (!selectedStage) return;
    warp({
      stage: selectedStage.id,
      room: customRoom,
      spawn: customSpawn,
      layer: customLayer,
    });
  }, [selectedStage, customRoom, customSpawn, customLayer, warp]);

  const rescan = useCallback(() => {
    bridge.dispatch({
      type: EDispatchType.MapRescan,
      stage: selectedStage?.id,
    });
    scanQuery.refetch();
  }, [bridge, selectedStage?.id, scanQuery]);

  return {
    state,
    stages,
    categories,
    selectedCategory,
    setSelectedCategory,
    stageQuery,
    setStageQuery,
    filteredStages,
    selectedStage,
    setSelectedStageId,
    scan,
    scanLoading,
    selectedRoom,
    setSelectedRoomNo,
    selectedLayerNo,
    setSelectedLayerNo,
    customRoom,
    setCustomRoom,
    customSpawn,
    setCustomSpawn,
    customLayer,
    setCustomLayer,
    warp,
    warpToRoom,
    warpCustom,
    rescan,
  };
}
