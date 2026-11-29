import type { TCatalogInstalled, TCatalogMod } from "@/types/modBrowser";

export function installedEntry(mod: TCatalogMod, installs: readonly TCatalogInstalled[]): TCatalogInstalled | undefined {
  return installs.find((entry) => entry.slug === mod.slug) ?? installs.find((entry) => entry.manual && entry.id === mod.slug);
}
