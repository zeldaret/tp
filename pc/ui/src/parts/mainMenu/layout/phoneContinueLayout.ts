import type { TUiScale } from "@/types/engine";
import type { TPhoneContinueLayout } from "@/types/mainMenu";

export function phoneContinueLayout(ui: TUiScale, width: number): TPhoneContinueLayout {
  const { px } = ui;
  const pad = px(36);
  const innerWidth = width - pad * 2;
  const columnGap = px(24);

  return {
    pad,
    innerWidth,
    titleFont: px(40),
    titleGap: px(18),
    ruleGap: px(20),
    nameFont: px(30),
    areaFont: px(22),
    areaGap: px(8),
    heartSize: px(22),
    heartSpacing: px(26),
    heartsPerRow: 10,
    heartsGap: px(16),
    statsGap: px(22),
    columnGap,
    columnWidth: Math.floor((innerWidth - columnGap) / 2),
    captionFont: px(16),
    captionGap: px(6),
    valueFont: px(23),
    skeletonBar: px(14),
  };
}
