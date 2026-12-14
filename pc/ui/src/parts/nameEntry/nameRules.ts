import { ENameField } from "@/types/nameEntry";
import type { TNameRule, TNewGameNames } from "@/types/nameEntry";

export const defaultNames: TNewGameNames = { playerName: "Link", horseName: "Epona" };

const nameMaxLength = 8;
const fileNameMaxLength = 24;
const nameCharacters = /[A-Za-z0-9 ,.]/;
const fileNameCharacters = /[A-Za-z0-9 ,._-]/;

export const nameRules: Readonly<Record<ENameField, TNameRule>> = {
  [ENameField.Hero]: { label: "HERO", fallback: defaultNames.playerName, maxLength: nameMaxLength, characters: nameCharacters },
  [ENameField.Horse]: { label: "HORSE", fallback: defaultNames.horseName, maxLength: nameMaxLength, characters: nameCharacters },
  [ENameField.File]: { label: "SAVE FILE", fallback: "", maxLength: fileNameMaxLength, characters: fileNameCharacters },
};
