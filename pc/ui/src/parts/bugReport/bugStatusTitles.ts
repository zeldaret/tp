import { EReportPhase } from "@/types/report";

export const bugStatusTitles: Readonly<Record<EReportPhase, string>> = {
  [EReportPhase.Idle]: "",
  [EReportPhase.Sending]: "Sending your report",
  [EReportPhase.Sent]: "Thank you, your report was sent",
  [EReportPhase.Failed]: "The report could not be sent",
};
