import type { TUiScale } from "@/types/engine";
import type { TFirstRunLayout } from "@/types/firstRun";

export function firstRunLayout(ui: TUiScale): TFirstRunLayout {
  const { px } = ui;

  return {
    subtitleFont: px(24),
    subtitleGap: px(30),
    cardWidth: px(440),
    cardHeight: px(320),
    cardGap: px(64),
    rowGap: px(30),
    checkWidth: px(620),
    checkHeight: px(56),
    buttonGap: px(21),
    buttonWidth: px(300),
    buttonHeight: px(60),
    buttonFont: px(23),
  };
}
