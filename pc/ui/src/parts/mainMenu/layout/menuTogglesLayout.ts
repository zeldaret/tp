import { EFormFactor } from "@/types/engine";
import type { TUiScale } from "@/types/engine";
import type { TMenuTogglesLayout } from "@/types/mainMenu";

export function menuTogglesLayout({ px, formFactor }: TUiScale): TMenuTogglesLayout {
  if (formFactor === EFormFactor.Phone) {
    return {
      button: px(48),
      icon: px(28),
      gap: px(14),
    };
  }

  return {
    button: px(34),
    icon: px(20),
    gap: px(10),
  };
}
