import { ECatalogModStatus } from "@/types/modBrowser";
import type { TCatalogInstalled, TCatalogMod } from "@/types/modBrowser";
import { installedEntry } from "./installedEntry";

export function catalogModStatus(mod: TCatalogMod, installs: readonly TCatalogInstalled[], installingSlug: string): ECatalogModStatus {
  if (installingSlug === mod.slug) return ECatalogModStatus.Installing;

  const installed = installedEntry(mod, installs);
  if (!installed) return ECatalogModStatus.Available;
  if (installed.manual) return ECatalogModStatus.Manual;

  return installed.version === mod.latestVersion ? ECatalogModStatus.Installed : ECatalogModStatus.Outdated;
}
