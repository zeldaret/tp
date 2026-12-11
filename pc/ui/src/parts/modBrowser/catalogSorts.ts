import type { TCatalogOption } from "@/types/modBrowser";

export const catalogSorts: readonly TCatalogOption[] = [
  { value: "trending", label: "Trending" },
  { value: "downloads", label: "Most Downloaded" },
  { value: "likes", label: "Most Liked" },
  { value: "updated", label: "Recently Updated" },
  { value: "newest", label: "Newest" },
  { value: "name", label: "Name A-Z" },
];
