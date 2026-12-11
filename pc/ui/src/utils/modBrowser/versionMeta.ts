import type { TCatalogVersion } from "@/types/modBrowser";
import { formatBytes } from "@/utils/format/formatBytes";
import { formatDate } from "@/utils/format/formatDate";

export function versionMeta(version: TCatalogVersion): string {
  const parts: string[] = [];
  const released = formatDate(version.releasedAt);
  if (released) parts.push(released);
  if (version.gameVersion) parts.push(`Game ${version.gameVersion}`);
  if (version.fileSize > 0) parts.push(formatBytes(version.fileSize));

  return parts.join("  ·  ");
}
