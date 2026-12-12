import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TLockupAnchor, TLockupPose, TPressStartLayout } from "@/types/pressStart";
import { pageFrameLayout } from "@/components/page/pageFrameLayout";

const restCenterY = 0.43;
const lockupHeight = 400;
const crestSize = 140;
const crestCenterY = 101;
const wordsWidth = 1200;
const wordsHeight = 192;
const wordsCenterY = 273;
const promptOffset = 250;
const plateLeft = 96;
const plateTop = 62;
const plateHeight = 66;

function centeredBox(x: number, y: number, width: number, height: number): TBox {
  const left = Math.round(x - width / 2);
  const top = Math.round(y - height / 2);

  return { left, top, width: Math.round(width), height: Math.round(height) };
}

function pose(anchor: TLockupAnchor, scale: number): TLockupPose {
  const offset = (localY: number): number => (localY - lockupHeight / 2) * anchor.scale;
  const crestSide = crestSize * anchor.scale;

  return {
    crest: centeredBox(anchor.x, anchor.y + offset(crestCenterY), crestSide, crestSide),
    words: centeredBox(anchor.x, anchor.y + offset(wordsCenterY), wordsWidth * scale, wordsHeight * scale),
  };
}

function plateAnchor(left: number, top: number, height: number): TLockupAnchor {
  return {
    x: left + height * 0.9,
    y: top + height / 2,
    scale: (height * 1.6) / lockupHeight,
  };
}

function desktopLayout({ screen, scale, px }: TUiScale): TPressStartLayout {
  const rest: TLockupAnchor = { x: screen.width / 2, y: screen.height * restCenterY, scale };
  const cornerInset = Math.round(96 * scale * 0.6);

  return {
    rest: pose(rest, scale),
    raised: pose(plateAnchor(plateLeft * scale, plateTop * scale, plateHeight * scale), scale),
    promptTop: Math.round(rest.y + promptOffset * scale),
    promptFont: 22 * scale,
    promptGlyph: px(28),
    touchPrompt: false,
    cornerFont: 17 * scale,
    cornerLeft: cornerInset,
    cornerRight: cornerInset,
    cornerBottom: Math.round(34 * scale),
  };
}

function phoneLayout(ui: TUiScale): TPressStartLayout {
  const { screen, scale, px } = ui;
  const frame = pageFrameLayout(ui);
  const plate = frame.titlePlate;
  const rest: TLockupAnchor = { x: screen.width / 2, y: screen.height * restCenterY, scale };

  return {
    rest: pose(rest, scale),
    raised: pose(plateAnchor(plate.left, plate.top, plate.height), scale),
    promptTop: Math.round(rest.y + promptOffset * scale),
    promptFont: px(26),
    promptGlyph: px(32),
    touchPrompt: true,
    cornerFont: frame.versionFont,
    cornerLeft: frame.gutterLeft,
    cornerRight: frame.gutterRight,
    cornerBottom: frame.footerPadBottom + px(14),
  };
}

export function pressStartLayout(ui: TUiScale): TPressStartLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneLayout(ui) : desktopLayout(ui);
}
