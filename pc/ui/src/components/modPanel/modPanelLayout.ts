import type { TUiScale } from "@/types/engine";
import type { TModPanelLayout } from "@/types/modUi";
import { centerBox } from "@/engine/boxes/centerBox";

const designWidth = 780;
const designHeight = 560;
const screenWidthShare = 0.86;
const screenHeightShare = 0.82;

export function modPanelLayout({ screen, px }: TUiScale): TModPanelLayout {
  const margin = px(20);
  const pad = px(18);
  const headerHeight = px(48);
  const headerGap = px(10);
  const barWidth = px(20);
  const barGap = px(8);
  const chromeHeight = pad * 2 + headerHeight + headerGap;

  const maxWidth = Math.max(px(360), screen.width - margin * 2 - pad * 2);
  const maxHeight = Math.max(px(280), screen.height - margin * 2 - chromeHeight);
  const contentWidth = Math.min(maxWidth, Math.round(screen.width * screenWidthShare));
  const contentHeight = Math.min(maxHeight, Math.round(screen.height * screenHeightShare));
  const viewWidth = Math.max(px(280), contentWidth - barWidth - barGap);
  const screenBox = { left: 0, top: 0, width: screen.width, height: screen.height };

  return {
    card: centerBox(screenBox, contentWidth + pad * 2, contentHeight + chromeHeight),
    pad,
    headerHeight,
    headerGap,
    contentWidth,
    contentHeight,
    viewWidth,
    barWidth,
    barGap,
    titleFont: px(22),
    closeWidth: px(140),
    closeHeight: px(44),
    closeFont: px(16),
    content: {
      width: viewWidth,
      height: contentHeight,
      scale: Math.min(1, viewWidth / designWidth, contentHeight / designHeight),
    },
  };
}
