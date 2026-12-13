import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TPageFrameLayout } from "@/types/layout";

function desktopFrame({ screen, px }: TUiScale): TPageFrameLayout {
  const headerHeight = px(112);
  const footerHeight = px(92);
  const gutter = px(96);
  const contentTop = headerHeight + px(44);
  const contentBottom = screen.height - footerHeight - px(30);

  return {
    headerHeight,
    footerHeight,
    footerPadBottom: 0,
    gutterLeft: gutter,
    gutterRight: gutter,
    titlePlate: { left: gutter, top: px(79), width: px(400), height: px(66) },
    hintFont: px(19),
    versionFont: px(17),
    legendRight: px(58),
    showLegend: true,
    content: { left: gutter, top: contentTop, width: screen.width - gutter * 2, height: contentBottom - contentTop },
  };
}

function phoneFrame({ screen, px, safeArea }: TUiScale): TPageFrameLayout {
  const headerHeight = px(76);
  const footerPadBottom = px(safeArea.bottom);
  const footerHeight = px(52) + footerPadBottom;
  const gutterLeft = px(40 + safeArea.left);
  const gutterRight = px(40 + safeArea.right);
  const plateHeight = px(52);
  const contentTop = headerHeight + Math.round(plateHeight / 2) + px(18);
  const contentBottom = screen.height - footerHeight - px(16);

  return {
    headerHeight,
    footerHeight,
    footerPadBottom,
    gutterLeft,
    gutterRight,
    titlePlate: { left: gutterLeft, top: headerHeight - Math.round(plateHeight / 2), width: px(360), height: plateHeight },
    hintFont: px(22),
    versionFont: px(20),
    legendRight: gutterRight,
    showLegend: false,
    content: { left: gutterLeft, top: contentTop, width: screen.width - gutterLeft - gutterRight, height: contentBottom - contentTop },
  };
}

export function pageFrameLayout(ui: TUiScale): TPageFrameLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneFrame(ui) : desktopFrame(ui);
}
