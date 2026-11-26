import type { TBox } from "./layout";

export enum EUpdatePhase {
  Idle = "idle",
  Checking = "checking",
  UpToDate = "upToDate",
  Available = "available",
  Downloading = "downloading",
  Installing = "installing",
  Installed = "installed",
  Failed = "failed",
}

export enum EUpdateAction {
  Install = "install",
  OpenPage = "openPage",
  Check = "check",
  Restart = "restart",
  Skip = "skip",
}

export enum ENoteKind {
  Heading = "heading",
  Bullet = "bullet",
  Text = "text",
}

export type TUpdateRelease = {
  version: string;
  name: string;
  notes: string;
  published: string;
  pageUrl: string;
  size: number;
};

export type TUpdateState = {
  phase: EUpdatePhase;
  current: string;
  canInstall: boolean;
  latest: TUpdateRelease | null;
  updated: TUpdateRelease | null;
  releases: TUpdateRelease[];
  error: string;
  received: number;
  total: number;
};

export type TUpdateButton = {
  label: string;
  action: EUpdateAction;
};

export type TUpdateHeadline = {
  title: string;
  detail: string;
};

export type TNoteLine = {
  kind: ENoteKind;
  text: string;
};

export type TUpdaterActions = {
  check: () => void;
  install: () => void;
  restart: () => void;
  acknowledge: () => void;
  openPage: (url: string) => void;
};

export type TUpdater = {
  state: TUpdateState | null;
  actions: TUpdaterActions;
};

export type TUpdatePromptLayout = {
  panel: TBox;
  head: TBox;
  notes: TBox;
  footer: TBox;
  buttonWidth: number;
  buttonHeight: number;
  buttonGap: number;
  buttonFont: number;
  titleFont: number;
  font: number;
  barHeight: number;
};

export type TUpdatesLayout = {
  status: TBox;
  changelog: TBox;
  buttonWidth: number;
  buttonHeight: number;
  buttonGap: number;
  buttonFont: number;
  titleFont: number;
  font: number;
  barHeight: number;
  entryGap: number;
};
