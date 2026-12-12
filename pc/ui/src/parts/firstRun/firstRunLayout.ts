import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TFirstRunLayout } from "@/types/firstRun";
import { pageContent, splitRow } from "@/engine/boxes";

const textShare = 0.36;

function phoneLayout(ui: TUiScale): TFirstRunLayout {
  const { px } = ui;
  const [text, cards] = splitRow(pageContent(ui), textShare, px(40));
  const cardGap = px(28);

  return {
    columns: { text, cards },
    subtitleFont: px(28),
    subtitleGap: 0,
    cardWidth: Math.floor((cards.width - cardGap) / 2),
    cardHeight: cards.height,
    cardGap,
    rowGap: 0,
    checkWidth: text.width,
    checkHeight: px(88),
    checkFont: px(23),
    buttonGap: px(16),
    buttonWidth: text.width,
    buttonHeight: px(88),
    buttonFont: px(26),
  };
}

function desktopLayout({ px }: TUiScale): TFirstRunLayout {
  return {
    columns: null,
    subtitleFont: px(24),
    subtitleGap: px(30),
    cardWidth: px(440),
    cardHeight: px(320),
    cardGap: px(64),
    rowGap: px(30),
    checkWidth: px(620),
    checkHeight: px(56),
    checkFont: px(21),
    buttonGap: px(21),
    buttonWidth: px(300),
    buttonHeight: px(60),
    buttonFont: px(23),
  };
}

export function firstRunLayout(ui: TUiScale): TFirstRunLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui) : desktopLayout(ui);
}
