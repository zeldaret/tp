import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";

export function parchmentBody({ px }: TUiScale, box: TBox, font: number): TBox {
  const padX = px(64);
  const padY = px(84);
  const titleHeight = Math.round(font * 1.9);

  return { left: padX, top: padY + titleHeight, width: box.width - padX * 2, height: box.height - padY * 2 - titleHeight };
}
