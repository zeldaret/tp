import { ENameKeyAction } from "@/types/nameEntry";
import type { TNameKey } from "@/types/nameEntry";

export function keyLabel(key: TNameKey, upper: boolean, doneLabel: string): string {
  if (key.action === ENameKeyAction.Type) return upper ? key.label.toUpperCase() : key.label;
  if (key.action === ENameKeyAction.Done) return doneLabel;

  return key.label;
}
