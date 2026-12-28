import { EReportField } from "@/types/report";
import type { TReportFieldRule } from "@/types/report";

export const reportFieldRules: Readonly<Record<EReportField, TReportFieldRule>> = {
  [EReportField.Title]: { title: "Title", limit: 80, multiline: false, capital: true },
  [EReportField.Description]: { title: "Description", limit: 2000, multiline: true, capital: true },
  [EReportField.Contact]: { title: "Contact", limit: 120, multiline: false, capital: false },
};
