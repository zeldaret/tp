import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";

export function pageContent({ screen, px }: TUiScale): TBox {
  const top = px(112) + px(44);
  const bottom = screen.height - px(92) - px(30);
  const gutter = px(96);

  return { left: gutter, top, width: screen.width - gutter * 2, height: bottom - top };
}
