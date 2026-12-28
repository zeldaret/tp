import { EPauseItem } from "@/types/pause";
import type { TPauseEntry } from "@/types/pause";
import { useReportFacts } from "@/hooks/report/useReportFacts";
import { pauseMoreItems } from "@/parts/pause/pauseItems";

export function usePauseMoreItems(): readonly TPauseEntry[] {
  const facts = useReportFacts();

  return facts?.available ? pauseMoreItems : pauseMoreItems.filter((entry) => entry.key !== EPauseItem.BugReport);
}
