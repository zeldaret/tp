import { ELoad } from "@/types/modBrowser";
import type { TCatalogListing } from "@/types/modBrowser";
import { resultRange } from "./resultRange";

export function listingStatus(listing: TCatalogListing | undefined): string {
  if (listing?.load === ELoad.Loading) return "Loading...";
  if (listing?.load === ELoad.Failed && listing.mods.length > 0) return "Could not refresh, showing earlier results";

  return resultRange(listing);
}
