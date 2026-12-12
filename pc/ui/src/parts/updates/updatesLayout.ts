import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TUpdatesLayout } from "@/types/updates";
import { pageContent, splitRow } from "@/engine/boxes";
import { panelBody } from "@/utils/panels/panelBody";

function phoneLayout(ui: TUiScale): TUpdatesLayout {
  const { px } = ui;
  const [status, changelog] = splitRow(pageContent(ui), 0.44, px(24));

  return {
    status,
    changelog,
    buttonWidth: panelBody(ui, status, false).width,
    buttonHeight: px(88),
    buttonGap: px(16),
    buttonFont: px(26),
    titleFont: px(32),
    font: px(22),
    barHeight: px(12),
    entryGap: px(24),
  };
}

function desktopLayout(ui: TUiScale): TUpdatesLayout {
  const { px } = ui;
  const [status, changelog] = splitRow(pageContent(ui), 0.42, px(32));

  return {
    status,
    changelog,
    buttonWidth: px(240),
    buttonHeight: px(56),
    buttonGap: px(14),
    buttonFont: px(20),
    titleFont: px(34),
    font: px(20),
    barHeight: px(10),
    entryGap: px(28),
  };
}

export function updatesLayout(ui: TUiScale): TUpdatesLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui) : desktopLayout(ui);
}
