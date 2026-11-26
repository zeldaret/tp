import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import { centerBox } from "@/engine/boxes";

const panelDesignWidth = 780;
const panelDesignHeight = 560;

export type TModPanelLayout = {
  shade: TBox;
  card: TBox;
  pad: number;
  headerHeight: number;
  headerGap: number;
  contentWidth: number;
  contentHeight: number;
  viewWidth: number;
  barWidth: number;
  barGap: number;
  titleFont: number;
  closeWidth: number;
  closeHeight: number;
  closeFont: number;
  scale: number;
};

export function modPanelLayout(ui: TUiScale): TModPanelLayout {
  const { screen, px } = ui;
  const margin = px(20);
  const pad = px(18);
  const headerHeight = px(48);
  const headerGap = px(10);
  const barWidth = px(20);
  const barGap = px(8);

  const maxWidth = Math.max(px(360), screen.width - margin * 2 - pad * 2);
  const maxHeight = Math.max(px(280), screen.height - margin * 2 - pad * 2 - headerHeight - headerGap);
  const contentWidth = Math.min(maxWidth, Math.round(screen.width * 0.86));
  const contentHeight = Math.min(maxHeight, Math.round(screen.height * 0.82));
  const cardWidth = contentWidth + pad * 2;
  const cardHeight = contentHeight + pad * 2 + headerHeight + headerGap;
  const viewWidth = Math.max(px(280), contentWidth - barWidth - barGap);
  const scale = Math.min(1, viewWidth / panelDesignWidth, contentHeight / panelDesignHeight);
  const card = centerBox({ left: 0, top: 0, width: screen.width, height: screen.height }, cardWidth, cardHeight);

  return {
    shade: { left: 0, top: 0, width: screen.width, height: screen.height },
    card,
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
    scale,
  };
}
