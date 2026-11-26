import type { TMapRoom } from "@/types/mapLoader";

export function layerSpawn(room: TMapRoom, layerNo: number): number {
  const spawns = room.layers.find((layer) => layer.layerNo === layerNo)?.spawns ?? [];
  if (spawns.length === 0 || spawns.includes(room.defaultSpawn)) return room.defaultSpawn;

  return spawns[0] ?? room.defaultSpawn;
}
