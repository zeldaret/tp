import type { TMapRoom, TMapTarget } from "@/types/mapLoader";
import { defaultLayer } from "./defaultLayer";
import { layerSpawn } from "./layerSpawn";

export function roomTarget(room: TMapRoom): TMapTarget {
  const layer = defaultLayer(room);

  return { room: room.roomNo, spawn: layerSpawn(room, layer), layer };
}
