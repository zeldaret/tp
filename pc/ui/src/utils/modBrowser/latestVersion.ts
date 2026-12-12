import type { TCatalogDetail, TCatalogVersion } from "@/types/modBrowser";

export function latestVersion(mod: TCatalogDetail): TCatalogVersion | undefined {
  return mod.versions.find((version) => version.version === mod.latestVersion) ?? mod.versions[0];
}
