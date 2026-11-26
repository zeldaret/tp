import type { TMapLayer } from "@/types/mapLoader";

export function layerLabel(layer: TMapLayer): string {
  return layer.name ? `${layer.name} (L${layer.layerNo})` : `L${layer.layerNo}`;
}
