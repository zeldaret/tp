import { EModKind } from "@/types/mods";

const kindTags: Readonly<Record<EModKind, string>> = {
  [EModKind.Code]: "CODE",
  [EModKind.Asset]: "ASSETS",
  [EModKind.Mixed]: "CODE + ASSETS",
};

export function kindTag(kind: EModKind): string {
  return kindTags[kind] ?? kindTags[EModKind.Code];
}
