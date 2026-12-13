import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TMorePanelLayout } from "@/types/mainMenu";
import { pageContent } from "@/engine/boxes";

export function morePanelLayout(ui: TUiScale): TMorePanelLayout {
  const { px } = ui;
  if (ui.formFactor === EFormFactor.Phone) {
    const content = pageContent(ui);
    const width = px(620);
    const height = px(330);

    return {
      panel: { left: Math.round(content.left + (content.width - width) / 2), top: Math.round(content.top + (content.height - height) / 2), width, height },
      pad: px(32),
      slabTop: px(56),
      slabHeight: px(100),
      slabGap: px(18),
      crestSize: px(120),
    };
  }

  return {
    panel: { left: px(685), top: px(28), width: px(640), height: px(440) },
    pad: px(40),
    slabTop: px(70),
    slabHeight: px(112),
    slabGap: px(22),
    crestSize: px(150),
  };
}
