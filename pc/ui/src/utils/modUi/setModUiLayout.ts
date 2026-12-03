import type { TModUiLayout } from "@/types/modUi";
import { installModUi } from "./installModUi";

export function setModUiLayout(layout: TModUiLayout): void {
  installModUi().layout = layout;
}
