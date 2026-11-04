import type { TUiScale } from "@/types/engine";
import type { TPanelPadding } from "@/types/panels";

export function panelPadding({ px }: TUiScale, titled: boolean): TPanelPadding {
  const pad = px(26);
  const plateHeight = px(52);

  return { pad, plateHeight, top: titled ? Math.round(plateHeight / 2 + pad * 0.7) : pad };
}
