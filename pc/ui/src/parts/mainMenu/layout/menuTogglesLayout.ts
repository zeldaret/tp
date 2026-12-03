import type { TUiScale } from "@/types/engine";
import type { TMenuTogglesLayout } from "@/types/mainMenu";

export function menuTogglesLayout({ px }: TUiScale): TMenuTogglesLayout {
  return {
    button: px(34),
    icon: px(20),
    gap: px(10),
  };
}
