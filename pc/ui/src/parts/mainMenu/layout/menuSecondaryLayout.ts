import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TMenuSecondaryLayout } from "@/types/mainMenu";
import { phoneMenuLayout } from "./phoneMenuLayout";

export function menuSecondaryLayout(ui: TUiScale, slabCount: number): TMenuSecondaryLayout {
  const { screen, px } = ui;
  if (ui.formFactor === EFormFactor.Phone) {
    const phone = phoneMenuLayout(ui, slabCount);
    const buttonHeight = px(64);
    const gap = px(18);

    return {
      row: { left: phone.slabs.left, top: phone.slabs.top + phone.slabs.height - buttonHeight, width: phone.slabs.width, height: buttonHeight },
      buttonWidth: Math.floor((phone.slabs.width - gap) / 2),
      buttonHeight,
      gap,
      font: px(22),
    };
  }

  const buttonHeight = px(46);

  return {
    row: { left: 0, top: screen.height - px(122) - buttonHeight, width: screen.width, height: buttonHeight },
    buttonWidth: px(330),
    buttonHeight,
    gap: px(28),
    font: px(19),
  };
}
