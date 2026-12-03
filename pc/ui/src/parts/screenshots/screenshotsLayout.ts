import type { TUiScale } from "@/types/engine";
import type { TScreenshotsLayout } from "@/types/screenshots";
import { centerBox, pageContent, snapBox, takeBottom } from "@/engine/boxes";

const columns = 4;
const rows = 3;
const aspect = 16 / 9;

export function screenshotsLayout(ui: TUiScale): TScreenshotsLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const gap = px(24);
  const footerHeight = px(52);
  const captionHeight = px(40);
  const frameInset = px(10);
  const [gridArea, footer] = takeBottom(content, footerHeight, gap);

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
    frameInset,
    buttonHeight: footerHeight,
    buttonWidth: px(300),
    captionFont: px(17),
    buttonFont: px(21),
    markerSize: px(30),
  };
}
