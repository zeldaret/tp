import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TMapLoaderLayout } from "@/types/mapLoader";
import { takeBottom, takeTop } from "@/engine/boxes";

function desktopMapLoader({ px }: TUiScale, body: TBox): TMapLoaderLayout {
  const [tabs, afterTabs] = takeTop(body, px(50), px(22));
  const [rest, footer] = takeBottom(afterTabs, px(68), 0);
  const [content, notice] = takeBottom(rest, px(30), px(10));
  const font = px(18);

  return {
    tabs,
    body: content,
    notice,
    footer,
    tabFont: px(19),
    rowHeight: px(42),
    headerHeight: px(36),
    font,
    detailFont: Math.round(font * 0.72),
    buttonWidth: px(200),
    buttonHeight: px(50),
    searchHeight: px(46),
    searchFont: px(17),
    searchShare: 0.4,
    stepperWidth: px(30),
    stepperHeight: px(30),
    stepperFont: Math.round(font * 0.9),
    stepperGap: px(28),
    stepperLabelHeight: 0,
    stepperVertical: false,
    stacked: false,
  };
}

function phoneMapLoader({ px }: TUiScale, body: TBox): TMapLoaderLayout {
  const sideWidth = px(400);
  const sideGap = px(24);
  const [main, notice] = takeBottom(body, px(30), px(12));
  const side = { left: main.left + main.width - sideWidth, top: main.top, width: sideWidth, height: main.height };
  const content = { left: main.left, top: main.top, width: main.width - sideWidth - sideGap, height: main.height };
  const [tabs, footer] = takeTop(side, px(60), px(12));
  const buttonHeight = px(88);
  const buttonGap = px(16);
  const stepperGap = px(8);
  const stepperLabelHeight = px(40);
  const stepperSpace = footer.height - buttonHeight - buttonGap - stepperLabelHeight;
  const stepperHeight = Math.min(px(88), Math.floor(stepperSpace / 2));
  const stepperWidth = Math.floor((sideWidth - stepperGap * 2) / 3);

  return {
    tabs,
    body: content,
    notice,
    footer,
    tabFont: px(22),
    rowHeight: px(88),
    headerHeight: px(40),
    font: px(24),
    detailFont: px(20),
    buttonWidth: sideWidth,
    buttonHeight,
    searchHeight: px(64),
    searchFont: px(22),
    searchShare: 1,
    stepperWidth,
    stepperHeight,
    stepperFont: px(22),
    stepperGap,
    stepperLabelHeight,
    stepperVertical: true,
    stacked: true,
  };
}

export function pauseMapLoaderLayout(ui: TUiScale, body: TBox): TMapLoaderLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneMapLoader(ui, body) : desktopMapLoader(ui, body);
}
