import { useState } from "react";
import { useBridgeEvent, useBridgeQuery } from "@getcreact/creact";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EReportKind, EReportPhase } from "@/types/report";
import type { TReport, TReportState } from "@/types/report";
import { useAppBridge } from "@/bridge/useAppBridge";

const emptyState: TReportState = { phase: EReportPhase.Idle, progress: 0, reportId: null, folder: "", error: null, crash: null };

export function useReport(): TReport {
  const bridge = useAppBridge();
  const query = useBridgeQuery(bridge, EBridgeQuery.ReportState);
  const [pushed, setPushed] = useState<TReportState | null>(null);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ReportChanged) setPushed(event.state);
  });

  return {
    state: pushed ?? query.data ?? (query.error ? emptyState : null),
    actions: {
      sendCrash: (report) => bridge.dispatch({ type: EDispatchType.ReportSend, kind: EReportKind.Crash, ...report }),
      sendBug: (report) => bridge.dispatch({ type: EDispatchType.ReportSend, kind: EReportKind.Bug, ...report }),
      retry: () => bridge.dispatch({ type: EDispatchType.ReportRetry }),
      reset: () => bridge.dispatch({ type: EDispatchType.ReportReset }),
      restart: () => bridge.dispatch({ type: EDispatchType.ReportRestart }),
      turnOffMod: () => bridge.dispatch({ type: EDispatchType.ReportTurnOffMod }),
      close: () => bridge.dispatch({ type: EDispatchType.ReportClose }),
      openFolder: () => bridge.dispatch({ type: EDispatchType.ReportOpenFolder }),
    },
  };
}
