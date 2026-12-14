import { ENameKeyAction } from "@/types/nameEntry";
import type { TNameKey } from "@/types/nameEntry";

function typeKeys(characters: string): TNameKey[] {
  return [...characters].map((character) => ({ action: ENameKeyAction.Type, label: character, span: 1 }));
}

export const keyboardUnits = 10;

export const nameKeys: readonly (readonly TNameKey[])[] = [
  typeKeys("abcdefghij"),
  typeKeys("klmnopqrst"),
  [...typeKeys("uvwxyz,."), { action: ENameKeyAction.Space, label: "Space", span: 2 }],
  typeKeys("1234567890"),
  [
    { action: ENameKeyAction.Shift, label: "Shift", span: 2.5 },
    { action: ENameKeyAction.Delete, label: "Delete", span: 2.5 },
    { action: ENameKeyAction.Cancel, label: "Cancel", span: 2.5 },
    { action: ENameKeyAction.Done, label: "OK", span: 2.5 },
  ],
];
