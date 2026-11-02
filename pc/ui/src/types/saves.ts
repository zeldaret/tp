import type { TBox } from "./layout";

export type TSaveSlot = {
  index: number;
  empty: boolean;
  name: string | null;
  horseName: string | null;
  location: string | null;
  hours: number;
  rupees: number;
  hearts: number;
  lastPlayedISO: string | null;
};

export type TSaveFile = {
  id: string;
  filename: string;
  slots: TSaveSlot[];
};

export type TLatestSave = {
  loading: boolean;
  save: TSaveSlot | null;
};

export enum ESavesView {
  Slots = "slots",
  Log = "log",
}

export enum ESavesZone {
  File = "file",
  Slots = "slots",
  Tools = "tools",
}

export enum ELogAction {
  Copy = 0,
  Start = 1,
  Erase = 2,
}

export enum ESavesTool {
  OpenFolder = 0,
  DeleteFile = 1,
}

export type TSavesLayout = {
  content: TBox;
  fileBar: TBox;
  slots: TBox[];
  footer: TBox;
  logCard: TBox;
  logDetail: TBox;
  logActions: TBox;
  picker: TBox;
  buttonHeight: number;
  buttonWidth: number;
  barFont: number;
  buttonFont: number;
  bodyFont: number;
  smallFont: number;
};
