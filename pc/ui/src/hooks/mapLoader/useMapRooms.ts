import { useMemo, useState } from "react";
import { useBridgeQuery } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TMapPickedRoom, TMapRoom, TMapRooms, TMapStage } from "@/types/mapLoader";
import { defaultLayer } from "@/utils/mapLoader/defaultLayer";
import { layerSpawn } from "@/utils/mapLoader/layerSpawn";

const noRooms: TMapRoom[] = [];

export function useMapRooms(stage: TMapStage | null): TMapRooms {
  const bridge = useAppBridge();
  const stageId = stage?.id ?? "";
  const scan = useBridgeQuery(bridge, EBridgeQuery.MapScan, useMemo(() => ({ stage: stageId }), [stageId]));
  const list = scan.data?.stageId === stageId ? scan.data.rooms : noRooms;
  const [picked, setPicked] = useState<TMapPickedRoom | null>(null);
  const pickedRoomNo = picked?.stageId === stageId ? picked.roomNo : null;
  const selected = list.find((room) => room.roomNo === pickedRoomNo) ?? list[0] ?? null;

  const warpTo = (room: TMapRoom, layer: number): void => {
    bridge.dispatch({ type: EDispatchType.MapWarp, stage: stageId, room: room.roomNo, spawn: layerSpawn(room, layer), layer });
  };

  return {
    list,
    selected,
    select: (room) => setPicked({ stageId, roomNo: room.roomNo }),
    pickLayer: (room, layer) => warpTo(room, layer.layerNo),
    warp: (room) => warpTo(room, defaultLayer(room)),
  };
}
