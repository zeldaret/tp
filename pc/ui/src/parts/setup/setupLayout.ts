import type { TUiScale } from "@/types/engine";
import type { TSetupLayout } from "@/types/setup";
import { WORDMARK_ASPECT } from "@/components/branding/wordmarkGeometry";
import { snapBox } from "@/engine/boxes";
import { studioMarkBox } from "@/utils/branding/studioMark";

export function setupLayout(ui: TUiScale): TSetupLayout {
  const { screen, px } = ui;
  const markHeight = px(30);
  const markWidth = Math.round(markHeight * WORDMARK_ASPECT);
  const markTop = px(84);

  return {
    columnWidth: px(860),
    markRest: snapBox({ left: (screen.width - markWidth) / 2, top: markTop, width: markWidth, height: markHeight }),
    markLanded: studioMarkBox(screen),
    labelTop: markTop + markHeight + px(16),
    labelFont: px(14),
    labelSpacing: px(8),
    subtitleFont: px(23),
    bodyHeight: px(96),
    bodyGap: px(36),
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
