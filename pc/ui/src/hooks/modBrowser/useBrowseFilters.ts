import { useEffect, useRef, useState } from "react";
import type { TBrowseFilters, TCatalogQuery, TModBrowserActions, TModBrowserState } from "@/types/modBrowser";
import { useUiSound } from "@/hooks";
import { catalogSorts } from "@/parts/modBrowser/catalogSorts";
import { wrapIndex } from "@/utils/math/wrapIndex";

export function useBrowseFilters(state: TModBrowserState | null, actions: TModBrowserActions, perPage: number): TBrowseFilters {
  const sound = useUiSound();
  const [text, setText] = useState("");
  const [category, setCategory] = useState("");
  const [labels, setLabels] = useState<string[]>([]);
  const [official, setOfficial] = useState(false);
  const [sortIndex, setSortIndex] = useState(0);
  const started = useRef(false);
  const ready = state !== null;
  const listing = state?.listing;

  const run = (changes: Partial<TCatalogQuery>): void => {
    actions.search({ text, category, labels, official, sort: catalogSorts[sortIndex]?.value ?? "", page: 1, perPage, ...changes });
  };

  useEffect(() => {
    if (!ready || started.current) return;

    started.current = true;
    run({});
  }, [ready]);

  useEffect(() => {
    if (started.current && listing && listing.query.perPage !== perPage) run({ ...listing.query, perPage, page: 1 });
  }, [perPage]);

  const selectCategory = (slug: string): void => {
    sound.click();
    setCategory(slug);
    run({ category: slug });
  };

  const toggleLabel = (slug: string): void => {
    const next = labels.includes(slug) ? labels.filter((label) => label !== slug) : [...labels, slug];
    sound.click();
    setLabels(next);
    run({ labels: next });
  };

  const toggleOfficial = (): void => {
    sound.click();
    setOfficial(!official);
    run({ official: !official });
  };

  const cycleSort = (): void => {
    const next = wrapIndex(sortIndex + 1, catalogSorts.length);
    sound.click();
    setSortIndex(next);
    run({ sort: catalogSorts[next]?.value ?? "" });
  };

  const turnPage = (delta: number): void => {
    if (!listing) return;
    const page = listing.page + delta;
    if (page < 1 || page > listing.totalPages) return;

    sound.hover();
    run({ ...listing.query, page });
  };

  return {
    search: { text, setText, submit: () => run({}) },
    category: { selected: category, select: selectCategory },
    labels: { selected: labels, toggle: toggleLabel },
    official: { on: official, toggle: toggleOfficial },
    sort: { label: catalogSorts[sortIndex]?.label ?? "", cycle: cycleSort },
    turnPage,
  };
}
