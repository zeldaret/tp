import type { TUiScale } from "@/types/engine";
import type { TModPanelLayout } from "@/types/modUi";
import { pageFrameLayout } from "@/components/page/pageFrameLayout";

const designWidth = 780;
const designHeight = 560;
const maxContentWidth = 1000;

export function modPanelLayout(ui: TUiScale): TModPanelLayout {
  const { px } = ui;
  const frame = pageFrameLayout(ui);
  const barWidth = px(20);
  const barGap = px(8);

  const contentWidth = Math.min(frame.content.width, px(maxContentWidth));
  const contentHeight = frame.content.height;
  const viewWidth = Math.max(px(280), contentWidth - barWidth - barGap);

  return {
    box: {
      left: frame.content.left + Math.round((frame.content.width - contentWidth) / 2),
      top: frame.content.top,
      width: contentWidth,
      height: contentHeight,
    },
    content: {
      width: viewWidth,
      height: contentHeight,
      scale: Math.min(1, viewWidth / designWidth, contentHeight / designHeight),
    },
    contentWidth,
    contentHeight,
    viewWidth,
    barWidth,
    barGap,
  };
}
