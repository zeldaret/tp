import type { TUiScale } from "@/types/engine";
import type { TPauseLayout } from "@/types/pause";
import { pageContent, snapBox } from "@/engine/boxes";

export function pauseLayout(ui: TUiScale, slabCount: number, moreCount: number): TPauseLayout {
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
  const moreHeight = px(70) + moreCount * moreSlab + (moreCount - 1) * moreGap;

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
    more: snapBox({ left: left + columnWidth + px(64), top: top + px(26), width: px(640), height: moreHeight }),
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
  };
}
