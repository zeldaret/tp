import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TRowGeometry } from "@/types/settings";

function desktopRow(width: number, height: number, px: (basePixels: number) => number): TRowGeometry {
  const labelWidth = Math.round(width * 0.46);
  const padLeft = px(26);
  const arrowSize = Math.round(height * 0.44);
  const arrowGap = px(8);
  const rightPad = px(14);
  const controlWidth = Math.round(width - labelWidth - rightPad - 2 * (arrowSize + arrowGap));
  const controlHeight = Math.round(height * 0.66);

  return {
    labelWidth,
    padLeft,
    arrowSize,
    arrowHitWidth: arrowSize,
    arrowHitHeight: arrowSize,
    arrowGap,
    rightPad,
    controlWidth,
    controlHeight,
    controlHitHeight: controlHeight,
  };
}

function phoneRow(width: number, height: number, px: (basePixels: number) => number): TRowGeometry {
  const labelWidth = Math.round(width * 0.4);
  const padLeft = px(20);
  const arrowSize = Math.round(height * 0.42);
  const arrowHitWidth = px(72);
  const arrowGap = px(4);
  const rightPad = px(8);
  const controlWidth = Math.round(width - labelWidth - rightPad - 2 * (arrowHitWidth + arrowGap));
  const controlHeight = Math.round(height * 0.68);

  return {
    labelWidth,
    padLeft,
    arrowSize,
    arrowHitWidth,
    arrowHitHeight: height,
    arrowGap,
    rightPad,
    controlWidth,
    controlHeight,
    controlHitHeight: height,
  };
}

export function rowGeometry(width: number, height: number, { formFactor, px }: TUiScale): TRowGeometry {
  return formFactor === EFormFactor.Phone ? phoneRow(width, height, px) : desktopRow(width, height, px);
}
