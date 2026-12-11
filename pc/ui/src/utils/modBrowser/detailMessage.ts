import { ELoad } from "@/types/modBrowser";
import type { TCatalogDetailState, TCatalogMessage } from "@/types/modBrowser";

export function detailMessage(detail: TCatalogDetailState | undefined): TCatalogMessage {
  if (detail?.load === ELoad.Failed) return { title: "Mod Unavailable", body: detail.error };

  return { title: "Loading Mod", body: "Fetching the mod page from couragereborn.com." };
}
