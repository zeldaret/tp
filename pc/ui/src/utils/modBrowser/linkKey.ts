import type { TCatalogLink } from "@/types/modBrowser";

export function linkKey(link: TCatalogLink | null | undefined): string {
  return link ? `${link.kind}:${link.value}` : "";
}
