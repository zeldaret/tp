import { useMemo, useState } from "react";
import { useBridgeQuery } from "@getcreact/creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TMapPickedTarget, TMapRoom, TMapRooms, TMapStage } from "@/types/mapLoader";
import { layerSpawn } from "@/utils/mapLoader/layerSpawn";
import { roomTarget } from "@/utils/mapLoader/roomTarget";

const noRooms: TMapRoom[] = [];
const emptyTarget = { room: 0, spawn: 0, layer: 0 };

export function useMapRooms(stage: TMapStage | null): TMapRooms {
  const bridge = useAppBridge();
  const stageId = stage?.id ?? "";
  const scan = useBridgeQuery(bridge, EBridgeQuery.MapScan, useMemo(() => ({ stage: stageId }), [stageId]));
  const list = scan.data?.stageId === stageId ? scan.data.rooms : noRooms;
  const [picked, setPicked] = useState<TMapPickedTarget | null>(null);
  const firstRoom = list[0];
  const target = picked?.stageId === stageId ? picked : firstRoom ? roomTarget(firstRoom) : emptyTarget;
  const selected = list.find((room) => room.roomNo === target.room) ?? null;

  return {
    list,
    selected,
    target,
    select: (room) => setPicked({ stageId, ...roomTarget(room) }),
    selectLayer: (layer) => {
      const spawn = selected ? layerSpawn(selected, layer.layerNo) : target.spawn;
      setPicked({ ...target, stageId, layer: layer.layerNo, spawn });
    },
    step: (field, delta) => setPicked({ ...target, stageId, [field]: Math.max(0, target[field] + delta) }),
    warp: () => {
      if (stageId) bridge.dispatch({ type: EDispatchType.MapWarp, stage: stageId, ...target });
    },
  };
}
