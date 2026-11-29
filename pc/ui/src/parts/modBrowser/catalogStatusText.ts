import { ECatalogModStatus, ECompatibility } from "@/types/modBrowser";

export const catalogStatusTags: Readonly<Record<ECatalogModStatus, string | undefined>> = {
  [ECatalogModStatus.Available]: undefined,
  [ECatalogModStatus.Installing]: "Installing",
  [ECatalogModStatus.Installed]: "Installed",
  [ECatalogModStatus.Outdated]: "Update",
  [ECatalogModStatus.Manual]: "Installed manually",
};

export const catalogStatusNames: Readonly<Record<ECatalogModStatus, string>> = {
  [ECatalogModStatus.Available]: "Not installed",
  [ECatalogModStatus.Installing]: "Installing",
  [ECatalogModStatus.Installed]: "Installed",
  [ECatalogModStatus.Outdated]: "Update available",
  [ECatalogModStatus.Manual]: "Installed manually",
};

export const catalogInstallLabels: Readonly<Record<ECatalogModStatus, string | undefined>> = {
  [ECatalogModStatus.Available]: "Install",
  [ECatalogModStatus.Installing]: undefined,
  [ECatalogModStatus.Installed]: undefined,
  [ECatalogModStatus.Outdated]: "Update",
  [ECatalogModStatus.Manual]: undefined,
};

export const compatibilityNames: Readonly<Record<ECompatibility, string>> = {
  [ECompatibility.Compatible]: "Works with your game",
  [ECompatibility.NeedsNewerGame]: "Needs a newer game version",
  [ECompatibility.Unknown]: "Not stated",
};
