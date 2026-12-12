import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TScreenshotsGrid, TScreenshotsGridMetrics, TScreenshotsLayout } from "@/types/screenshots";
import { centerBox, pageContent, snapBox, takeBottom } from "@/engine/boxes";

const aspect = 16 / 9;

function gridCells(gridArea: TBox, metrics: TScreenshotsGridMetrics): TScreenshotsGrid {
  const { columns, rows, gap, captionHeight, frameInset } = metrics;
  const widthLimit = (gridArea.width - gap * (columns - 1)) / columns;
  const heightLimit = ((gridArea.height - gap * (rows - 1)) / rows - captionHeight - frameInset * 2) * aspect + frameInset * 2;
  const cellWidth = Math.floor(Math.min(widthLimit, heightLimit));
  const cellHeight = Math.round((cellWidth - frameInset * 2) / aspect) + frameInset * 2 + captionHeight;
  const grid = centerBox(gridArea, cellWidth * columns + gap * (columns - 1), cellHeight * rows + gap * (rows - 1));
  const cells = Array.from({ length: columns * rows }, (_, index) =>
    snapBox({
      left: grid.left + (index % columns) * (cellWidth + gap),
      top: grid.top + Math.floor(index / columns) * (cellHeight + gap),
      width: cellWidth,
      height: cellHeight,
    }),
  );

  return { grid, cells };
}

function desktopScreenshots(ui: TUiScale): TScreenshotsLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const columns = 4;
  const gap = px(24);
  const footerHeight = px(52);
  const captionHeight = px(40);
  const frameInset = px(10);
  const [gridArea, footer] = takeBottom(content, footerHeight, gap);
  const { cells } = gridCells(gridArea, { columns, rows: 3, gap, captionHeight, frameInset });

  const [viewerArea, viewerCaption] = takeBottom(content, captionHeight, px(12));
  const viewerWidth = Math.min(viewerArea.width, viewerArea.height * aspect);
  const viewer = centerBox(viewerArea, viewerWidth, viewerWidth / aspect);

  return {
    content,
    cells,
    columns,
    captionHeight,
    footer,
    viewer,
    viewerCaption,
    pager: null,
    panel: null,
    frameInset,
    buttonHeight: footerHeight,
    buttonWidth: px(300),
    captionFont: px(17),
    buttonFont: px(21),
    markerSize: px(30),
  };
}

function phoneScreenshots(ui: TUiScale): TScreenshotsLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const columns = 4;
  const gap = px(16);
  const buttonHeight = px(88);
  const captionHeight = px(36);
  const frameInset = px(8);
  const pagerWidth = px(72);
  const panelWidth = px(340);
  const panelGap = px(24);

  const [gridRow, footer] = takeBottom(content, buttonHeight, gap);
  const gridArea = { left: gridRow.left + pagerWidth + gap, top: gridRow.top, width: gridRow.width - (pagerWidth + gap) * 2, height: gridRow.height };
  const { grid, cells } = gridCells(gridArea, { columns, rows: 2, gap, captionHeight, frameInset });
  const previous = { left: grid.left - gap - pagerWidth, top: grid.top, width: pagerWidth, height: grid.height };
  const next = { left: grid.left + grid.width + gap, top: grid.top, width: pagerWidth, height: grid.height };

  const viewerWidth = Math.round(Math.min(content.width - panelWidth - panelGap, content.height * aspect));
  const viewerHeight = Math.round(viewerWidth / aspect);
  const group = centerBox(content, viewerWidth + panelGap + panelWidth, viewerHeight);
  const viewer = { left: group.left, top: group.top, width: viewerWidth, height: viewerHeight };
  const panelBox = { left: group.left + viewerWidth + panelGap, top: group.top, width: panelWidth, height: viewerHeight };

  return {
    content,
    cells,
    columns,
    captionHeight,
    footer,
    viewer,
    viewerCaption: panelBox,
    pager: { previous, next, arrowSize: px(52) },
    panel: { box: panelBox, buttonHeight, gap: px(14), titleFont: px(28), bodyFont: px(21), arrowSize: px(48) },
    frameInset,
    buttonHeight,
    buttonWidth: px(320),
    captionFont: px(20),
    buttonFont: px(24),
    markerSize: px(34),
  };
}

export function screenshotsLayout(ui: TUiScale): TScreenshotsLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneScreenshots(ui) : desktopScreenshots(ui);
}
