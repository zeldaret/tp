import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TSetupLayout } from "@/types/setup";
import { WORDMARK_ASPECT } from "@/components/branding/wordmarkGeometry";
import { pageContent, snapBox } from "@/engine/boxes";
import { studioMarkLayout } from "@/utils/branding/studioMark";

function phoneLayout(ui: TUiScale): TSetupLayout {
  const { screen, px, safeArea } = ui;
  const markHeight = px(30);
  const markWidth = Math.round(markHeight * WORDMARK_ASPECT);
  const markTop = px(36);
  const buttonWidth = px(340);
  const actionsGap = px(56);

  return {
    columnWidth: Math.min(px(760), pageContent(ui).width - buttonWidth - actionsGap),
    markRest: snapBox({ left: (screen.width - markWidth) / 2, top: markTop, width: markWidth, height: markHeight }),
    markLanded: studioMarkLayout(ui).mark,
    labelTop: markTop + markHeight + px(14),
    labelFont: px(16),
    labelSpacing: px(8),
    subtitleFont: px(26),
    bodyHeight: px(110),
    bodyGap: px(28),
    fieldHeight: px(72),
    fieldFont: px(22),
    fieldLabelFont: px(17),
    progressFont: px(22),
    actionsStacked: true,
    actionsGap,
    buttonWidth,
    buttonHeight: px(88),
    buttonGap: px(16),
    buttonFont: px(26),
    versionFont: px(20),
    versionRight: px(40 + safeArea.right),
    versionBottom: px(16 + safeArea.bottom),
  };
}

function desktopLayout(ui: TUiScale): TSetupLayout {
  const { screen, px } = ui;
  const markHeight = px(30);
  const markWidth = Math.round(markHeight * WORDMARK_ASPECT);
  const markTop = px(84);

  return {
    columnWidth: px(860),
    markRest: snapBox({ left: (screen.width - markWidth) / 2, top: markTop, width: markWidth, height: markHeight }),
    markLanded: studioMarkLayout(ui).mark,
    labelTop: markTop + markHeight + px(16),
    labelFont: px(14),
    labelSpacing: px(8),
    subtitleFont: px(23),
    bodyHeight: px(96),
    bodyGap: px(36),
    fieldHeight: px(58),
    fieldFont: px(20),
    fieldLabelFont: px(15),
    progressFont: px(19),
    actionsStacked: false,
    actionsGap: px(24),
    buttonWidth: px(230),
    buttonHeight: px(58),
    buttonGap: px(28),
    buttonFont: px(22),
    versionFont: px(17),
    versionRight: px(96),
    versionBottom: px(38),
  };
}

export function setupLayout(ui: TUiScale): TSetupLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui) : desktopLayout(ui);
}
