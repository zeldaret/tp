import { ECompatibility, EInstallPhase } from "@/types/modBrowser";
import type { ECatalogModStatus, TCatalogDetail, TCatalogInstall } from "@/types/modBrowser";
import { catalogInstallLabels } from "@/parts/modBrowser/catalogStatusText";
import { latestVersion } from "./latestVersion";

export function installAction(mod: TCatalogDetail, status: ECatalogModStatus, install: TCatalogInstall): string | undefined {
  if (install.phase === EInstallPhase.Downloading) return undefined;
  if (latestVersion(mod)?.compatibility === ECompatibility.NeedsNewerGame) return undefined;

  return catalogInstallLabels[status];
}
