import { EInstallPhase } from "@/types/modBrowser";
import type { TCatalogInstall } from "@/types/modBrowser";
import { formatBytes } from "@/utils/format/formatBytes";

export function installProgress(install: TCatalogInstall): string {
  if (install.phase !== EInstallPhase.Downloading) return "";
  if (install.total > 0) return `Downloading ${Math.floor((install.received / install.total) * 100)}%`;
  if (install.received > 0) return `Downloading ${formatBytes(install.received)}`;

  return "Starting download";
}
