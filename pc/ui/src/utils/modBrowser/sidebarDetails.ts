import type { TCatalogDetail, TDetailRow } from "@/types/modBrowser";
import { formatDate } from "@/utils/format/formatDate";
import { latestVersion } from "./latestVersion";

export function sidebarDetails(mod: TCatalogDetail): TDetailRow[] {
  const version = latestVersion(mod);
  const rows: TDetailRow[] = [
    { label: "Updated", value: formatDate(mod.updatedAt) },
    { label: "Created", value: formatDate(mod.createdAt) },
    { label: "Game code", value: mod.gameCode },
    { label: "Latest version", value: mod.latestVersion ? `v${mod.latestVersion}` : "" },
    { label: "Game version", value: version?.gameVersion ?? "" },
    { label: "License", value: mod.license },
  ];

  return rows.filter((row) => row.value !== "");
}
