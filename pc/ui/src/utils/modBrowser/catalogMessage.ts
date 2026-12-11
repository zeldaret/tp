import { ELoad } from "@/types/modBrowser";
import type { TCatalogMessage, TModBrowserState } from "@/types/modBrowser";

export function catalogMessage(state: TModBrowserState | null): TCatalogMessage {
  if (state && !state.online) {
    return { title: "Downloads Unavailable", body: "This build was made without network support. Mods can still be added through the mods folder." };
  }
  if (state?.listing.load === ELoad.Failed) return { title: "Mod Site Unavailable", body: state.listing.error };
  if (state?.listing.load === ELoad.Ready && state.listing.query.text) return { title: "No Matches", body: "No mods match this search. Try other words or another category." };
  if (state?.listing.load === ELoad.Ready) return { title: "No Mods Yet", body: "Nothing is listed here right now. Check back later." };

  return { title: "Loading Mods", body: "Fetching the list of mods from couragereborn.com." };
}
