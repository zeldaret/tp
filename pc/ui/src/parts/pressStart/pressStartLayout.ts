import type { TViewport } from "@/types/engine";
import type { TBox } from "@/types/layout";
import type { TLockupAnchor, TLockupPose, TPressStartLayout } from "@/types/pressStart";

const DESIGN_WIDTH = 1920;
const DESIGN_HEIGHT = 1080;
const REST_CENTER_Y = 0.43;
const LOCKUP_HEIGHT = 400;
const CREST_SIZE = 140;
const CREST_CENTER_Y = 101;
const WORDS_WIDTH = 1200;
const WORDS_HEIGHT = 192;
const WORDS_CENTER_Y = 273;
const PLATE_LEFT = 96;
const PLATE_TOP = 62;
const PLATE_HEIGHT = 66;

function centeredBox(x: number, y: number, width: number, height: number): TBox {
  const left = Math.round(x - width / 2);
  const top = Math.round(y - height / 2);

  return { left, top, width: Math.round(width), height: Math.round(height) };
}

function pose(anchor: TLockupAnchor, u: number): TLockupPose {
  const offset = (localY: number): number => (localY - LOCKUP_HEIGHT / 2) * anchor.scale;
  const crestSize = CREST_SIZE * anchor.scale;

  return {
    crest: centeredBox(anchor.x, anchor.y + offset(CREST_CENTER_Y), crestSize, crestSize),
    words: centeredBox(anchor.x, anchor.y + offset(WORDS_CENTER_Y), WORDS_WIDTH * u, WORDS_HEIGHT * u),
  };
}

export function pressStartLayout(screen: TViewport): TPressStartLayout {
  const u = Math.min(screen.width / DESIGN_WIDTH, screen.height / DESIGN_HEIGHT);
  const plateHeight = PLATE_HEIGHT * u;
  const rest: TLockupAnchor = { x: screen.width / 2, y: screen.height * REST_CENTER_Y, scale: u };
  const raised: TLockupAnchor = {
    x: PLATE_LEFT * u + plateHeight * 0.9,
    y: PLATE_TOP * u + plateHeight / 2,
    scale: (plateHeight * 1.6) / LOCKUP_HEIGHT,
  };

  return {
    u,
    screen,
    rest: pose(rest, u),
    raised: pose(raised, u),
    promptTop: Math.round(rest.y + 250 * u),
    promptFont: 22 * u,
    cornerFont: 17 * u,
    cornerInset: Math.round(96 * u * 0.6),
    cornerBottom: Math.round(34 * u),
  };
}
