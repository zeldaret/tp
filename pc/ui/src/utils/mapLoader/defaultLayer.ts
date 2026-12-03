import type { TMapRoom } from "@/types/mapLoader";

export function defaultLayer(room: TMapRoom): number {
  if (room.forcedLayer >= 0) return room.forcedLayer;

  return room.layers[0]?.layerNo ?? 0;
}
