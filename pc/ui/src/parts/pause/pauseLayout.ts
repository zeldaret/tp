import type { TUiScale } from "@/types/engine";
import type { TPauseLayout } from "@/types/pause";
import { pageContent, snapBox } from "@/engine/boxes";

export function pauseLayout(ui: TUiScale, slabCount: number, moreCount: number): TPauseLayout {
  const { px } = ui;
  const content = pageContent(ui);
  const columnWidth = px(680);
  const left = content.left + px(8);
  const top = content.top + px(6);
  const slabHeight = px(66);
  const gap = px(12);
  const slabs = Array.from({ length: slabCount }, (_, index) =>
    snapBox({ left, top: top + index * (slabHeight + gap), width: columnWidth, height: slabHeight }),
  );

  const bottomHeight = px(50);
  const bottomGap = px(24);
  const bottomWidth = Math.round((columnWidth - bottomGap) / 2);
  const bottomTop = content.top + content.height - bottomHeight;

  const moreSlab = px(100);
  const moreGap = px(18);
  const moreHeight = px(70) + moreCount * moreSlab + (moreCount - 1) * moreGap;

  return {
    slabs,
    bottom: [
      snapBox({ left, top: bottomTop, width: bottomWidth, height: bottomHeight }),
      snapBox({ left: left + bottomWidth + bottomGap, top: bottomTop, width: columnWidth - bottomWidth - bottomGap, height: bottomHeight }),
    ],
    more: snapBox({ left: left + columnWidth + px(64), top: top + px(26), width: px(640), height: moreHeight }),
    moreSlab,
    moreGap,
    slabFont: px(26),
    bottomFont: px(19),
  };
}
