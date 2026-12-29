import type { TBox } from "./layout";

export enum ESetupStep {
  Idle = "idle",
  Pick = "pick",
  ChooseMode = "chooseMode",
  Extracting = "extracting",
  Converting = "converting",
  Done = "done",
  Error = "error",
  Finished = "finished",
}

export enum ESetupError {
  NotDisc = "notDisc",
  WrongDisc = "wrongDisc",
  WiiDisc = "wiiDisc",
  Format = "format",
  Read = "read",
  Corrupt = "corrupt",
  Convert = "convert",
  Busy = "busy",
  NotGameFolder = "notGameFolder",
}

export enum EAssetSourceMode {
  DiscImage = 0,
  ExtractedUnswapped = 1,
  ExtractedSwapped = 2,
}

export enum ESetupAction {
  Browse = "browse",
  BrowseFolder = "browseFolder",
  Back = "back",
  ModeDisc = "modeDisc",
  ModeExtractedUnswapped = "modeExtractedUnswapped",
  ModeExtractedSwapped = "modeExtractedSwapped",
  Extract = "extract",
  Retry = "retry",
  Continue = "continue",
  Quit = "quit",
}

export type TSetupState = {
  active: boolean;
  step: ESetupStep;
  path: string;
  isFolder: boolean;
  done: number;
  total: number;
  error: ESetupError | null;
};

export type TSetupButton = {
  action: ESetupAction;
  label: string;
  danger?: boolean;
  disabled?: boolean;
};

export type TSetupProgress = {
  value: number | null;
  label: string;
};

export type TSetupLayout = {
  columnWidth: number;
  markRest: TBox;
  markLanded: TBox;
  labelTop: number;
  labelFont: number;
  labelSpacing: number;
  subtitleFont: number;
  bodyHeight: number;
  bodyGap: number;
  fieldHeight: number;
  fieldFont: number;
  fieldLabelFont: number;
  progressFont: number;
  actionsStacked: boolean;
  actionsGap: number;
  buttonWidth: number;
  buttonHeight: number;
  buttonGap: number;
  buttonFont: number;
  versionFont: number;
  versionRight: number;
  versionBottom: number;
};

export type TMarkFrame = {
  box: TBox;
  opacity: number;
  glow: number;
};
