import type { TUiScale } from "@/types/engine";
import type { TUpdatePromptLayout } from "@/types/updates";
import { centerBox, takeBottom, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

export function updatePromptLayout(ui: TUiScale): TUpdatePromptLayout {
  const { screen, px } = ui;
  const panel = centerBox({ left: 0, top: 0, width: screen.width, height: screen.height }, px(960), px(680));
  const body = panelBody(ui, panel, true);
  const [head, rest] = takeTop({ left: 0, top: 0, width: body.width, height: body.height }, px(110), px(18));
  const [notes, footer] = takeBottom(rest, px(140), px(18));

  return {
    panel,
    head,
    notes,
    footer,
    buttonWidth: px(240),
    buttonHeight: px(56),
    buttonGap: px(14),
    buttonFont: px(20),
    titleFont: px(32),
    font: px(20),
    barHeight: px(10),
  };
}
