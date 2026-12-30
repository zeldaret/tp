import { EReportPhase } from "@/types/report";

export const crashTitles: Readonly<Record<EReportPhase, string>> = {
  [EReportPhase.Idle]: "Courage Reborn has crashed",
  [EReportPhase.Sending]: "Courage Reborn has crashed",
  [EReportPhase.Sent]: "Thank you",
  [EReportPhase.Failed]: "Courage Reborn has crashed",
};

export const crashQuestions: Readonly<Record<EReportPhase, string>> = {
  [EReportPhase.Idle]: "Send a report to Linifadomra?",
  [EReportPhase.Sending]: "Sending your report",
  [EReportPhase.Sent]: "Your report was sent",
  [EReportPhase.Failed]: "The report could not be sent",
};

export const includedNote = "Sends the error, your system, the place you were in, your settings and your mods";

export const modIncludedNote = "Sends Linifadomra the error, your system, the place, your settings and your mods";

export const dumpNote = "A memory dump can hold personal data, such as your user name and file paths";
