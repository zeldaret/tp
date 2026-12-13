import type { TBox } from "./layout";

export enum EGear {
  WoodenSword = "woodenSword",
  OrdonSword = "ordonSword",
  MasterSword = "masterSword",
  LightSword = "lightSword",
  WoodenShield = "woodenShield",
  OrdonShield = "ordonShield",
  HylianShield = "hylianShield",
  HeroClothes = "heroClothes",
  ZoraArmor = "zoraArmor",
  MagicArmor = "magicArmor",
}

export enum ECollectModel {
  FusedShadow = "fusedShadow",
  Mirror = "mirror",
}

export type TCollectModel = {
  model: ECollectModel;
  pieces: number;
};

export type TSaveSlot = {
  index: number;
  empty: boolean;
  name: string | null;
  horseName: string | null;
  location: string | null;
  hours: number;
  rupees: number;
  hearts: number;
  heartPieces: number;
  fusedShadows: number;
  mirrorShards: number;
  poeSouls: number;
  gear: EGear[];
  equipped: EGear[];
  collectModel: TCollectModel | null;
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
  NewFile = 1,
  DeleteFile = 2,
}

export type TSavesRail = {
  card: TBox;
  switcher: TBox;
  tools: TBox;
  detailFont: number;
  countFont: number;
  arrowSize: number;
};

export type TSavesLayout = {
  content: TBox;
  fileBar: TBox;
  slots: TBox[];
  footer: TBox;
  rail: TSavesRail | null;
  logCard: TBox;
  logDetail: TBox;
  logActions: TBox;
  logActionsStacked: boolean;
  picker: TBox;
  pickerRowHeight: number;
  pickerRowFont: number;
  pickerRowGap: number;
  pickerToolHeight: number;
  pickerToolGap: number;
  emptyButtonWidth: number;
  emptyGap: number;
  toolGap: number;
  buttonHeight: number;
  buttonWidth: number;
  barFont: number;
  buttonFont: number;
  bodyFont: number;
  smallFont: number;
};
