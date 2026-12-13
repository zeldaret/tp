import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TUpdatePromptLayout } from "@/types/updates";
import { centerBox, splitRow, takeBottom, takeTop } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

function phoneLayout(ui: TUiScale): TUpdatePromptLayout {
  const { screen, px, safeArea } = ui;
  const left = px(40 + safeArea.left);
  const top = px(56);
  const panel = { left, top, width: screen.width - left - px(40 + safeArea.right), height: screen.height - top - px(24 + safeArea.bottom) };
  const body = panelBody(ui, panel, true);
  const [side, notes] = splitRow({ left: 0, top: 0, width: body.width, height: body.height }, 0.46, px(32));
  const [head, rest] = takeTop(side, px(170), px(18));
  const [, footer] = takeBottom(rest, px(112), px(18));
  const buttonGap = px(16);

  return {
    panel,
    head,
    notes,
    footer,
    buttonWidth: Math.floor((footer.width - buttonGap) / 2),
    buttonHeight: px(88),
    buttonGap,
    buttonFont: px(22),
    titleFont: px(30),
    font: px(22),
    barHeight: px(12),
  };
}

function desktopLayout(ui: TUiScale): TUpdatePromptLayout {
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

export function updatePromptLayout(ui: TUiScale): TUpdatePromptLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui) : desktopLayout(ui);
}
