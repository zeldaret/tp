import { EModKind } from "@/types/mods";

const kindNames: Readonly<Record<EModKind, string>> = {
  [EModKind.Code]: "Code mod",
  [EModKind.Asset]: "Asset mod",
  [EModKind.Mixed]: "Code and assets",
};

export function kindName(kind: EModKind): string {
  return kindNames[kind] ?? kindNames[EModKind.Code];
}
