import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TReportFacts } from "@/types/report";
import { useAppBridge } from "@/bridge/useAppBridge";

export function useReportFacts(): TReportFacts | null {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.ReportFacts);
  const [pushed, setPushed] = useState<TReportFacts | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ReportChanged) setPushed(event.facts);
  });

  return pushed ?? query.data;
}
