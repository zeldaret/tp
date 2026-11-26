import type { TBox } from "@/types/layout";
import type { TViewport } from "@/types/engine";

export const studioMarkWidth = 440;
export const studioMarkHeight = 69;
export const studioByHeight = 16;
export const studioByGap = 28;

export function studioMarkBox(screen: TViewport): TBox {
  const content = studioByHeight + studioByGap + studioMarkHeight;

  return {
    left: (screen.width - studioMarkWidth) / 2,
    top: (screen.height - content) / 2 + studioByHeight + studioByGap,
    width: studioMarkWidth,
    height: studioMarkHeight,
  };
}
