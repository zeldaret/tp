import type { TNewGameNames } from "@/types/nameEntry";

export const nameMaxLength = 8;

export const nameCharacters = /[A-Za-z0-9 ,.]/;

export const defaultNames: TNewGameNames = { playerName: "Link", horseName: "Epona" };
