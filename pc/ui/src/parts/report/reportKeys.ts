import { ENameKeyAction } from "@/types/nameEntry";
import type { TNameKey } from "@/types/nameEntry";

function typeKeys(characters: string): TNameKey[] {
  return [...characters].map((character) => ({ action: ENameKeyAction.Type, label: character, span: 1 }));
}

export const reportKeyUnits = 10;

export const reportKeys: readonly (readonly TNameKey[])[] = [
  typeKeys("1234567890"),
  typeKeys("abcdefghij"),
  typeKeys("klmnopqrst"),
  typeKeys("uvwxyz,.?'"),
  typeKeys("@-_!:/()#+"),
  [
    { action: ENameKeyAction.Shift, label: "Shift", span: 2.5 },
    { action: ENameKeyAction.Space, label: "Space", span: 2.5 },
    { action: ENameKeyAction.Delete, label: "Delete", span: 2.5 },
    { action: ENameKeyAction.Done, label: "Done", span: 2.5 },
  ],
];
