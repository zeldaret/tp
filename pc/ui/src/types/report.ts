import type { TBox } from "./layout";

export enum EReportPhase {
  Idle = "idle",
  Sending = "sending",
  Sent = "sent",
  Failed = "failed",
}

export enum EReportKind {
  Crash = "crash",
  Bug = "bug",
}

export enum EAfterReport {
  Restart = "restart",
  Close = "close",
}

export enum EReportField {
  Title = "title",
  Description = "description",
  Contact = "contact",
}

export enum EBugCategory {
  Graphics = "graphics",
  Gameplay = "gameplay",
  Audio = "audio",
  Controls = "controls",
  Freeze = "freeze",
  Other = "other",
}

export enum ECrashZone {
  Description = "description",
  Contact = "contact",
  Included = "included",
  Actions = "actions",
  Links = "links",
}

export enum EBugZone {
  Category = "category",
  Title = "title",
  Description = "description",
  Contact = "contact",
  Screenshot = "screenshot",
  Log = "log",
  Send = "send",
}

export type TCrashMod = {
  id: string;
  name: string;
  starting: boolean;
  canTurnOff: boolean;
};

export type TCrashInfo = {
  summary: string;
  exception: string;
  place: string;
  time: string;
  version: string;
  system: string;
  details: string;
  logSize: number;
  dumpSize: number;
  mod: TCrashMod | null;
};

export type TReportState = {
  phase: EReportPhase;
  progress: number;
  reportId: string | null;
  folder: string;
  error: string | null;
  crash: TCrashInfo | null;
};

export type TReportFacts = {
  available: boolean;
  version: string;
  system: string;
  graphics: string;
  place: string;
  mods: number;
  screenshot: string | null;
};

export type TCrashReport = {
  description: string;
  contact: string;
  includeLog: boolean;
  includeDump: boolean;
  then: EAfterReport;
};

export type TBugReport = {
  category: EBugCategory;
  title: string;
  description: string;
  contact: string;
  includeScreenshot: boolean;
  includeLog: boolean;
};

export type TReportActions = {
  sendCrash: (report: TCrashReport) => void;
  sendBug: (report: TBugReport) => void;
  retry: () => void;
  reset: () => void;
  restart: () => void;
  turnOffMod: () => void;
  close: () => void;
  openFolder: () => void;
};

export type TReport = {
  state: TReportState | null;
  actions: TReportActions;
};

export type TReportTexts = Record<EReportField, string>;

export type TReportText = {
  texts: TReportTexts;
  typing: EReportField | null;
  keyboard: EReportField | null;
  change: (field: EReportField, value: string) => void;
  write: (field: EReportField) => void;
  focus: (field: EReportField) => void;
  blur: (field: EReportField) => void;
  stop: () => void;
};

export type TReportFieldRule = {
  title: string;
  limit: number;
  multiline: boolean;
  capital: boolean;
};

export type TCrashCheck = {
  label: string;
  detail: string;
  checked: boolean;
  onToggle: () => void;
};

export type TReportButton = {
  label: string;
  onPress: () => void;
};

export type TCrashLink = TReportButton & {
  quiet: boolean;
};

export type TBugCategory = {
  key: EBugCategory;
  label: string;
};

export type TReportKeyboardLayout = {
  panel: TBox;
  text: TBox;
  keyboard: TBox;
  keyHeight: number;
  keyGap: number;
  keyUnit: number;
  keyRadius: number;
  keyFont: number;
  textFont: number;
};

export type TCrashEmber = {
  left: number;
  top: number;
  size: number;
  durationMS: number;
  delayMS: number;
};

export type TCrashLayout = {
  column: TBox;
  statusDrop: number;
  details: TBox;
  crestSize: number;
  titleGap: number;
  sectionGap: number;
  buttonGap: number;
  linkGap: number;
  titleFont: number;
  questionFont: number;
  summaryFont: number;
  fieldFont: number;
  buttonFont: number;
  linkFont: number;
  sheetFont: number;
  noteFont: number;
  traceFont: number;
  descriptionHeight: number;
  contactHeight: number;
  buttonWidth: number;
  buttonHeight: number;
  linkHeight: number;
  checkFont: number;
  checkHeight: number;
};

export type TBugReportLayout = {
  categories: TBox;
  title: TBox;
  description: TBox;
  contact: TBox;
  screenshot: TBox;
  screenshotCheck: TBox;
  logCheck: TBox;
  facts: TBox;
  send: TBox;
  status: TBox;
  font: number;
  factsFont: number;
  buttonFont: number;
  statusButtonWidth: number;
  statusButtonHeight: number;
  crestSize: number;
};
