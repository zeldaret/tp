import type { TCatalogListing } from "@/types/modBrowser";

export function resultRange(listing: TCatalogListing | undefined): string {
  if (!listing || listing.total === 0) return "";
  const first = (listing.page - 1) * listing.query.perPage + 1;
  const last = Math.min(listing.page * listing.query.perPage, listing.total);

  return `${first}-${last} of ${listing.total}`;
}
