import { EFormFactor } from "@/types/engine";
import type { TUiScale, TViewport } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TStudioMarkLayout } from "@/types/branding";
import { WORDMARK_ASPECT } from "@/components/branding/wordmarkGeometry";

const studioMarkWidth = 440;
const studioMarkHeight = 69;
const studioByHeight = 16;
const studioByGap = 28;
const phoneMarkWidth = 620;

function centeredMark(screen: TViewport, byHeight: number, byGap: number, width: number, height: number): TBox {
  const content = byHeight + byGap + height;

  return {
    left: (screen.width - width) / 2,
    top: (screen.height - content) / 2 + byHeight + byGap,
    width,
    height,
  };
}

export function studioMarkBox(screen: TViewport): TBox {
  return centeredMark(screen, studioByHeight, studioByGap, studioMarkWidth, studioMarkHeight);
}

function phoneLayout({ screen, px }: TUiScale): TStudioMarkLayout {
  const byHeight = px(24);
  const byGap = px(36);
  const markWidth = px(phoneMarkWidth);
  const markHeight = Math.round(markWidth / WORDMARK_ASPECT);

  return {
    byFont: px(20),
    bySpacing: px(14),
    byHeight,
    byGap,
    mark: centeredMark(screen, byHeight, byGap, markWidth, markHeight),
  };
}

function desktopLayout({ screen }: TUiScale): TStudioMarkLayout {
  return {
    byFont: 13,
    bySpacing: 10,
    byHeight: studioByHeight,
    byGap: studioByGap,
    mark: studioMarkBox(screen),
  };
}

export function studioMarkLayout(ui: TUiScale): TStudioMarkLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui) : desktopLayout(ui);
}
