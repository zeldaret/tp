import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TPauseLayout } from "@/types/pause";
import { pageContent, snapBox } from "@/engine/boxes";

const phoneGridShare = 0.56;

function desktopPause(ui: TUiScale, slabCount: number, moreCount: number): TPauseLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const columnWidth = px(680);
  const left = content.left + px(8);
  const slabHeight = px(66);
  const gap = px(12);
  const stackHeight = slabCount * slabHeight + Math.max(0, slabCount - 1) * gap;

  const bottomHeight = px(50);
  const bottomGap = px(24);
  const bottomWidth = Math.round((columnWidth - bottomGap) / 2);
  const bottomTop = content.top + content.height - bottomHeight;

  const titleBottom = px(79) + px(66);
  const top = titleBottom + Math.round((bottomTop - titleBottom - stackHeight) / 2);

  const slabs = Array.from({ length: slabCount }, (_, index) =>
    snapBox({ left, top: top + index * (slabHeight + gap), width: columnWidth, height: slabHeight }),
  );

  const moreSlab = px(100);
  const moreGap = px(18);
  const moreHeight = Math.min(content.height, px(70) + moreCount * moreSlab + (moreCount - 1) * moreGap);
  const moreTop = Math.min(top + px(26), content.top + content.height - moreHeight);

  const mapLoaderGap = px(24);
  const mapLoaderLeft = left + columnWidth + mapLoaderGap;
  const availableWidth = content.left + content.width - mapLoaderLeft;
  const mapLoaderWidth = Math.max(px(520), availableWidth);
  const mapLoaderTop = content.top;
  const mapLoaderHeight = content.height;

  return {
    slabs,
    bottom: [
      snapBox({ left, top: bottomTop, width: bottomWidth, height: bottomHeight }),
      snapBox({ left: left + bottomWidth + bottomGap, top: bottomTop, width: columnWidth - bottomWidth - bottomGap, height: bottomHeight }),
    ],
    more: snapBox({ left: left + columnWidth + px(64), top: moreTop, width: px(640), height: moreHeight }),
    mapLoader: snapBox({
      left: mapLoaderLeft,
      top: mapLoaderTop,
      width: mapLoaderWidth,
      height: mapLoaderHeight,
    }),
    moreSlab,
    moreGap,
    slabFont: px(26),
    bottomFont: px(19),
    hintFont: Math.round(px(26) * 0.62),
    bottomFrameScale: 0.7,
  };
}

function phonePause(ui: TUiScale, slabCount: number, moreCount: number): TPauseLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const gap = px(14);
  const heroHeight = px(104);
  const slabHeight = px(88);
  const gridWidth = Math.round(content.width * phoneGridShare);
  const columnWidth = Math.floor((gridWidth - gap) / 2);
  const gridSlabCount = Math.max(0, slabCount - 1);
  const rowCount = Math.ceil(gridSlabCount / 2);
  const gridHeight = heroHeight + (rowCount + 1) * (slabHeight + gap);
  const left = content.left;
  const top = content.top + Math.max(0, Math.round((content.height - gridHeight) / 2));
  const gridTop = top + heroHeight + gap;

  const cell = (position: number, alone: boolean): TBox => {
    const column = position % 2;
    const cellTop = gridTop + Math.floor(position / 2) * (slabHeight + gap);
    if (alone) return snapBox({ left, top: cellTop, width: gridWidth, height: slabHeight });

    const cellLeft = column === 0 ? left : left + columnWidth + gap;
    const cellWidth = column === 0 ? columnWidth : gridWidth - columnWidth - gap;

    return snapBox({ left: cellLeft, top: cellTop, width: cellWidth, height: slabHeight });
  };

  const slabs = Array.from({ length: slabCount }, (_, index) => {
    if (index === 0) return snapBox({ left, top, width: gridWidth, height: heroHeight });

    const position = index - 1;
    return cell(position, position === gridSlabCount - 1 && position % 2 === 0);
  });

  const moreSlab = slabHeight;
  const moreGap = px(12);
  const moreLeft = left + gridWidth + px(32);
  const moreHeight = Math.min(content.height, px(70) + moreCount * moreSlab + (moreCount - 1) * moreGap);

  return {
    slabs,
    bottom: [cell(rowCount * 2, false), cell(rowCount * 2 + 1, false)],
    more: snapBox({
      left: moreLeft,
      top: content.top + Math.round((content.height - moreHeight) / 2),
      width: content.left + content.width - moreLeft,
      height: moreHeight,
    }),
    mapLoader: snapBox({ left: content.left, top: content.top + px(12), width: content.width, height: content.height - px(12) }),
    moreSlab,
    moreGap,
    slabFont: px(28),
    bottomFont: px(22),
    hintFont: px(20),
    bottomFrameScale: 1,
  };
}

export function pauseLayout(ui: TUiScale, slabCount: number, moreCount: number): TPauseLayout {
  return ui.formFactor === EFormFactor.Phone ? phonePause(ui, slabCount, moreCount) : desktopPause(ui, slabCount, moreCount);
}
