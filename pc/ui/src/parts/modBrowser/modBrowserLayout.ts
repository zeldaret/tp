import type { TUiScale } from "@/types/engine";
import type { TModBrowserLayout } from "@/types/modBrowser";
import { pageContent, snapBox, takeBottom, takeTop } from "@/engine/boxes";

const columns = 4;

export function modBrowserLayout(ui: TUiScale): TModBrowserLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const gap = px(18);
  const codeWidth = px(340);
  const sideWidth = px(420);

  const [headerRow, belowHeader] = takeTop(content, px(46), px(12));
  const header = snapBox({ ...headerRow, width: headerRow.width - codeWidth - gap });
  const code = snapBox({ left: headerRow.left + headerRow.width - codeWidth, top: headerRow.top, width: codeWidth, height: headerRow.height });
  const [search, belowSearch] = takeTop(belowHeader, px(58), px(12));
  const [categories, belowCategories] = takeTop(belowSearch, px(44), px(12));
  const [toolbar, belowToolbar] = takeTop(belowCategories, px(40), px(16));
  const [grid, pager] = takeBottom(belowToolbar, px(48), px(14));

  const cardWidth = Math.floor((grid.width - gap * (columns - 1)) / columns);
  const coverHeight = Math.round((cardWidth * 9) / 16);
  const cardHeight = coverHeight + px(138);
  const rows = Math.max(1, Math.floor((grid.height + gap) / (cardHeight + gap)));

  const modMain = snapBox({ ...belowHeader, width: belowHeader.width - sideWidth - px(32) });
  const modSide = snapBox({ left: belowHeader.left + belowHeader.width - sideWidth, top: belowHeader.top, width: sideWidth, height: belowHeader.height });

  return {
    header,
    code,
    search,
    categories,
    toolbar,
    grid,
    pager,
    modMain,
    modSide,
    columns,
    rows,
    cardWidth,
    cardHeight,
    coverHeight,
    gap,
    font: px(19),
    smallFont: px(16),
    titleFont: px(34),
    buttonHeight: px(52),
    qrSize: px(140),
  };
}
