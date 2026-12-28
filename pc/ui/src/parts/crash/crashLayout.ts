import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TCrashLayout } from "@/types/report";
import { centerBox, snapBox } from "@/engine/boxes";

function desktopCrash({ screen, px }: TUiScale): TCrashLayout {
  const area = { left: 0, top: 0, width: screen.width, height: screen.height };
  const columnWidth = px(800);
  const columnTop = px(56);

  return {
    column: snapBox({ left: (screen.width - columnWidth) / 2, top: columnTop, width: columnWidth, height: screen.height - columnTop }),
    statusDrop: px(178),
    details: centerBox(area, px(900), px(600)),
    crestSize: px(190),
    titleGap: px(26),
    sectionGap: px(36),
    buttonGap: px(34),
    linkGap: px(20),
    titleFont: px(43),
    questionFont: px(26),
    summaryFont: px(18),
    fieldFont: px(21),
    buttonFont: px(25),
    linkFont: px(18),
    sheetFont: px(20),
    noteFont: px(17),
    traceFont: px(17),
    descriptionHeight: px(128),
    contactHeight: px(58),
    buttonWidth: px(320),
    buttonHeight: px(70),
    linkHeight: px(44),
    checkFont: px(20),
    checkHeight: px(50),
  };
}

function phoneCrash({ screen, px, safeArea }: TUiScale): TCrashLayout {
  const area = { left: 0, top: 0, width: screen.width, height: screen.height };
  const columnWidth = px(860);
  const columnTop = px(32 + safeArea.top);

  return {
    column: snapBox({ left: (screen.width - columnWidth) / 2, top: columnTop, width: columnWidth, height: screen.height - columnTop }),
    statusDrop: px(96),
    details: centerBox(area, px(1040), px(610)),
    crestSize: px(96),
    titleGap: px(12),
    sectionGap: px(22),
    buttonGap: px(11),
    linkGap: px(8),
    titleFont: px(40),
    questionFont: px(26),
    summaryFont: px(20),
    fieldFont: px(24),
    buttonFont: px(28),
    linkFont: px(22),
    sheetFont: px(24),
    noteFont: px(20),
    traceFont: px(18),
    descriptionHeight: px(98),
    contactHeight: px(62),
    buttonWidth: px(340),
    buttonHeight: px(72),
    linkHeight: px(60),
    checkFont: px(23),
    checkHeight: px(56),
  };
}

export function crashLayout(ui: TUiScale): TCrashLayout {
  return ui.formFactor === EFormFactor.Phone ? phoneCrash(ui) : desktopCrash(ui);
}
