import type { TUiScale } from "@/types/engine";
import type { TPhoneMenuLayout } from "@/types/mainMenu";
import { pageContent } from "@/engine/boxes";

const heroShare = 0.52;

export function phoneMenuLayout(ui: TUiScale, slabCount: number): TPhoneMenuLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const columnGap = px(24);
  const slabHeight = px(88);
  const slabGap = px(14);
  const secondaryHeight = px(64) + px(18);
  const columnHeight = slabCount * slabHeight + Math.max(0, slabCount - 1) * slabGap + secondaryHeight;
  const height = Math.min(content.height, Math.max(columnHeight, px(380)));
  const top = Math.round(content.top + (content.height - height) / 2);
  const heroWidth = Math.round((content.width - columnGap) * heroShare);
  const slabsLeft = content.left + heroWidth + columnGap;

  return {
    hero: { left: content.left, top, width: heroWidth, height },
    slabs: { left: slabsLeft, top, width: content.left + content.width - slabsLeft, height },
    slabHeight,
    slabGap,
  };
}
