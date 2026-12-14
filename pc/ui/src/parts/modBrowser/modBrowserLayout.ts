import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TModBrowserLayout } from "@/types/modBrowser";
import { pageContent, snapBox, takeBottom, takeTop } from "@/engine/boxes";

const columns = 4;
const phoneCardsPerPage = 8;

function phoneLayout(ui: TUiScale): TModBrowserLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const gap = px(14);
  const rowHeight = px(88);
  const railWidth = px(320);
  const railGap = px(24);
  const toolbarWidth = px(580);
  const sideWidth = px(420);
  const cardHeight = px(150);

  const rail = { left: content.left, top: content.top, width: railWidth, height: content.height };
  const main = { left: content.left + railWidth + railGap, top: content.top, width: content.width - railWidth - railGap, height: content.height };
  const [code, railRest] = takeTop(rail, rowHeight, gap);
  const [categories, pager] = takeBottom(railRest, rowHeight, gap);
  const [topRow, grid] = takeTop(main, rowHeight, gap);
  const search = { ...topRow, width: topRow.width - toolbarWidth - gap };
  const toolbar = { left: topRow.left + topRow.width - toolbarWidth, top: topRow.top, width: toolbarWidth, height: rowHeight };
  const phoneColumns = grid.width >= px(1100) ? 2 : 1;

  return {
    header: topRow,
    code,
    search,
    categories,
    toolbar,
    grid,
    pager,
    modMain: snapBox({ ...content, width: content.width - sideWidth - railGap }),
    modSide: snapBox({ left: content.left + content.width - sideWidth, top: content.top, width: sideWidth, height: content.height }),
    showHeader: false,
    showStatus: false,
    showQr: false,
    columns: phoneColumns,
    rows: Math.ceil(phoneCardsPerPage / phoneColumns),
    cardWidth: Math.floor((grid.width - gap * (phoneColumns - 1)) / phoneColumns),
    cardHeight,
    coverWidth: Math.round((cardHeight * 4) / 3),
    coverHeight: cardHeight,
    gap,
    categoryHeight: rowHeight,
    chipHeight: rowHeight,
    chipRadius: Math.round(rowHeight / 2),
    pagerButtonWidth: px(110),
    pagerGap: px(12),
    font: px(22),
    smallFont: px(20),
    searchFont: px(22),
    titleFont: px(32),
    buttonHeight: rowHeight,
    uninstallHeight: rowHeight,
    qrSize: px(140),
  };
}

export function modBrowserLayout(ui: TUiScale): TModBrowserLayout {
  if (ui.formFactor === EFormFactor.Phone) return phoneLayout(ui);

  const { px } = ui;
  const content = pageContent(ui);
  const gap = px(18);
  const codeWidth = px(340);
  const sideWidth = px(420);
  const buttonHeight = px(52);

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
    showHeader: true,
    showStatus: true,
    showQr: true,
    columns,
    rows,
    cardWidth,
    cardHeight,
    coverWidth: cardWidth,
    coverHeight,
    gap,
    categoryHeight: categories.height,
    chipHeight: px(38),
    chipRadius: px(19),
    pagerButtonWidth: px(200),
    pagerGap: px(24),
    font: px(19),
    smallFont: px(16),
    searchFont: px(20),
    titleFont: px(34),
    buttonHeight,
    uninstallHeight: Math.round(buttonHeight * 0.85),
    qrSize: px(140),
  };
}
