import type { EToastTone } from "./toast";
import type { CrBridge } from "@getcreact/creact";
import type { TDisplayMetrics } from "./engine";
import type { EPlayStyle } from "./firstRun";
import type { TPlayTime } from "./pause";
import type { TCatalogQuery, TModBrowserState } from "./modBrowser";
import type { TMod } from "./mods";
import type { EReportKind, TBugReport, TCrashReport, TReportFacts, TReportState } from "./report";
import type { TCollectModel, TSaveFile } from "./saves";
import type { TScreenshot } from "./screenshots";
import type { TSchemaCategory, TSettingValue, TSettingValues } from "./settings";
import type { TSetupState } from "./setup";
import type { TTexturePack, TTexturePackState, TTexturePacks } from "./texturePacks";
import type { TTheme } from "./themes";
import type { TUpdateState } from "./updates";
import type { TMapCutscene, TMapScan, TMapStage, TMapState, TMapWarp } from "./mapLoader";

export type TSticks = {
  lx: number;
  ly: number;
  rx: number;
  ry: number;
};

export type TPads = {
  devices: readonly { id: number; name: string }[];
  slots: readonly number[];
};

export enum EDispatchType {
  AudioPlay = "audio/play",
  AudioStop = "audio/stop",
  AudioSound = "audio/sound",
  GameStart = "game/start",
  GameExit = "game/exit",
  GameResume = "game/resume",
  GameRespawn = "game/respawn",
  GameTitle = "game/title",
  FreecamSet = "freecam/set",
  FreecamToggle = "freecam/toggle",
  FreecamMenu = "freecam/menu",
  SystemOpen = "system/open",
  Log = "system/log",
  SaveDelete = "save/delete",
  ModEnable = "mod/enable",
  ModMove = "mod/move",
  ModsRescan = "mods/rescan",
  ModBrowserSearch = "modbrowser/search",
  ModBrowserOpen = "modbrowser/open",
  ModBrowserPrefetch = "modbrowser/prefetch",
  ModBrowserEnter = "modbrowser/enter",
  ModBrowserInstall = "modbrowser/install",
  ModBrowserInstallLink = "modbrowser/install-link",
  ModBrowserUninstall = "modbrowser/uninstall",
  ModBrowserDismissLink = "modbrowser/dismiss-link",
  ScreenshotDelete = "screenshot/delete",
  ScreenshotMenu = "screenshot/menu",
  CollectShow = "collect/show",
  CollectHide = "collect/hide",
  SetupBrowse = "setup/browse",
  SetupBrowseFolder = "setup/browseFolder",
  SetupBack = "setup/back",
  SetupExtract = "setup/extract",
  SetupFinish = "setup/finish",
  PlayStyleChoose = "playstyle/choose",
  SettingSet = "setting/set",
  InputAssignPad = "input/assign-pad",
  InputSticksWatch = "input/sticks-watch",
  InputSticksTest = "input/sticks-test",
  SettingRebind = "setting/rebind",
  SettingRebindCancel = "setting/rebind-cancel",
  TexturePacksEnable = "texturepacks/enable",
  TexturePacksRescan = "texturepacks/rescan",
  TexturePackEnable = "texturepacks/pack-enable",
  TexturePackMove = "texturepacks/move",
  ThemeSelect = "themes/select",
  ThemesRescan = "themes/rescan",
  ModUiEmit = "modui/emit",
  ModUiShow = "modui/show",
  ModUiHide = "modui/hide",
  MapWarp = "map/warp",
  MapCutscene = "map/cutscene",
  UpdaterCheck = "updater/check",
  UpdaterInstall = "updater/install",
  UpdaterRestart = "updater/restart",
  UpdaterAcknowledge = "updater/acknowledge",
  UpdaterOpen = "updater/open",
  ReportSend = "report/send",
  ReportRetry = "report/retry",
  ReportReset = "report/reset",
  ReportRestart = "report/restart",
  ReportTurnOffMod = "report/turnOffMod",
  ReportClose = "report/close",
  ReportOpenFolder = "report/openFolder",
}

export enum ETrack {
  Splash = "splash",
  Menu = "menu",
  Rain = "rain",
  Bells = "bells",
}

export enum ESound {
  Hover = "hover",
  Click = "click",
  Start = "start",
}

export type TUiSound = {
  play: (sound: ESound) => void;
  hover: () => void;
  click: () => void;
  start: () => void;
};

export enum EStartMode {
  New = "new",
  Fresh = "fresh",
  FreshFile = "freshFile",
  Continue = "continue",
  Load = "load",
}

export enum ELogLevel {
  Debug = 0,
  Info = 1,
  Warn = 2,
  Error = 3
}

export type TGameStart = {
  mode: EStartMode;
  file?: string;
  slot?: number;
  fileName?: string;
  playerName?: string;
  horseName?: string;
};

export enum ESystemTarget {
  Mods = "mods",
  TexturePacks = "texturepacks",
  Saves = "saves",
  Themes = "themes",
  Screenshots = "screenshots",
}

export enum EBridgeEvent {
  InputConfirm = "input/confirm",
  InputEscape = "input/escape",
  InputPrev = "input/prev",
  InputNext = "input/next",
  InputExtra = "input/extra",
  InputExtraRelease = "input/extra-release",
  SavesChanged = "saves/changed",
  ModsChanged = "mods/changed",
  ModBrowserChanged = "modbrowser/changed",
  ModBrowserInstalled = "modbrowser/installed",
  ScreenshotsChanged = "screenshots/changed",
  ScreenshotSaved = "screenshots/saved",
  SetupChanged = "setup/changed",
  ThemesChanged = "themes/changed",
  MenuOpen = "menu/open",
  MenuClose = "menu/close",
  SettingChanged = "setting/changed",
  InputPadsChanged = "input/pads-changed",
  InputSticks = "input/sticks",
  SettingRebindResult = "setting/rebind-result",
  TexturePacksChanged = "texturepacks/changed",
  UpdaterChanged = "updater/changed",
  ReportChanged = "report/changed",
  Fps = "game/fps",
  FreecamState = "freecam/state",
  Phase = "game/phase",
  StartFailed = "game/start-failed",
  ModToast = "modui/toast",
  ControllerConnected = "input/controller-connected",
  ControllerDisconnected = "input/controller-disconnected",
  ModUiPopupShow = "modui/popup/show",
  ModUiPopupHide = "modui/popup/hide",
  ModUiPanelShow = "modui/panel/show",
  ModUiPanelHide = "modui/panel/hide",
  ModUiState = "modui/state",
}

export enum EBridgeQuery {
  SavesList = "saves/list",
  ModsList = "mods/list",
  ModBrowserState = "modbrowser/state",
  ScreenshotsList = "screenshots/list",
  InputController = "input/controller",
  InputPads = "input/pads",
  BootState = "boot/state",
  SetupState = "setup/state",
  GamePlayTime = "game/playtime",
  SettingsSchema = "settings/schema",
  SettingsValues = "settings/values",
  TexturePacksList = "texturepacks/list",
  TexturePacksState = "texturepacks/state",
  ThemesList = "themes/list",
  ModUiPopupActive = "modui/popup/active",
  ModUiPopupBundle = "modui/popup/bundle",
  ModUiPanelActive = "modui/panel/active",
  ModUiPanelBundle = "modui/panel/bundle",
  ModUiState = "modui/state",
  MapState = "map/state",
  MapStages = "map/stages",
  MapScan = "map/scan",
  MapCutscenes = "map/cutscenes",
  UpdaterState = "updater/state",
  ReportState = "report/state",
  ReportFacts = "report/facts",
  DisplayMetrics = "display/metrics",
}

export type TCommand =
  | { type: EDispatchType.AudioPlay; track: ETrack; startMs?: number }
  | { type: EDispatchType.AudioStop; track?: ETrack; fadeMs?: number }
  | { type: EDispatchType.AudioSound; sound: ESound }
  | ({ type: EDispatchType.GameStart } & TGameStart)
  | { type: EDispatchType.GameExit }
  | { type: EDispatchType.GameResume }
  | { type: EDispatchType.GameRespawn }
  | { type: EDispatchType.GameTitle }
  | { type: EDispatchType.FreecamSet; enabled: boolean }
  | { type: EDispatchType.FreecamToggle }
  | { type: EDispatchType.FreecamMenu }
  | { type: EDispatchType.SystemOpen; target: ESystemTarget }
  | { type: EDispatchType.SaveDelete; file: string }
  | { type: EDispatchType.ModEnable; id: string; enabled: boolean }
  | { type: EDispatchType.ModMove; id: string; index: number }
  | { type: EDispatchType.ModsRescan }
  | ({ type: EDispatchType.ModBrowserSearch } & TCatalogQuery)
  | { type: EDispatchType.ModBrowserOpen; slug: string }
  | { type: EDispatchType.ModBrowserPrefetch; slug: string }
  | { type: EDispatchType.ModBrowserEnter; text: string }
  | { type: EDispatchType.ModBrowserInstall }
  | { type: EDispatchType.ModBrowserInstallLink }
  | { type: EDispatchType.ModBrowserUninstall; id: string }
  | { type: EDispatchType.ModBrowserDismissLink }
  | { type: EDispatchType.ScreenshotDelete; file: string }
  | { type: EDispatchType.ScreenshotMenu; file: string; inMenu: boolean }
  | ({ type: EDispatchType.CollectShow } & TCollectModel)
  | { type: EDispatchType.CollectHide }
  | { type: EDispatchType.SetupBrowse }
  | { type: EDispatchType.SetupBrowseFolder }
  | { type: EDispatchType.SetupBack }
  | { type: EDispatchType.SetupExtract; path: string; mode: number }
  | { type: EDispatchType.SetupFinish }
  | { type: EDispatchType.PlayStyleChoose; style: EPlayStyle; menuEnabled: boolean }
  | { type: EDispatchType.SettingSet; id: string; value: TSettingValue }
  | { type: EDispatchType.SettingRebind; action: number; slot: number; source: "keyboard" | "gamepad" }
  | { type: EDispatchType.SettingRebindCancel }
  | { type: EDispatchType.InputAssignPad; slot: number; id: number }
  | { type: EDispatchType.InputSticksWatch; active: boolean }
  | { type: EDispatchType.InputSticksTest; active: boolean }
  | { type: EDispatchType.TexturePacksEnable; enabled: boolean }
  | { type: EDispatchType.TexturePacksRescan }
  | { type: EDispatchType.TexturePackEnable; id: string; enabled: boolean }
  | { type: EDispatchType.TexturePackMove; id: string; index: number }
  | { type: EDispatchType.ThemeSelect; id: string }
  | { type: EDispatchType.ThemesRescan }
  | { type: EDispatchType.ModUiEmit; modId: string; action: string; data?: unknown }
  | { type: EDispatchType.ModUiShow; modId: string }
  | { type: EDispatchType.ModUiHide }
  | ({ type: EDispatchType.MapWarp } & TMapWarp)
  | { type: EDispatchType.MapCutscene; event: string; stage: string }
  | { type: EDispatchType.UpdaterCheck }
  | { type: EDispatchType.UpdaterInstall }
  | { type: EDispatchType.UpdaterRestart }
  | { type: EDispatchType.UpdaterAcknowledge }
  | { type: EDispatchType.UpdaterOpen; url: string }
  | ({ type: EDispatchType.ReportSend; kind: EReportKind.Crash } & TCrashReport)
  | ({ type: EDispatchType.ReportSend; kind: EReportKind.Bug } & TBugReport)
  | { type: EDispatchType.ReportRetry }
  | { type: EDispatchType.ReportReset }
  | { type: EDispatchType.ReportRestart }
  | { type: EDispatchType.ReportTurnOffMod }
  | { type: EDispatchType.ReportClose }
  | { type: EDispatchType.ReportOpenFolder }
  | { type: EDispatchType.Log; level: ELogLevel; values: any[] };

export type TEvent =
  | { type: EBridgeEvent.InputConfirm }
  | { type: EBridgeEvent.InputEscape }
  | { type: EBridgeEvent.InputPrev }
  | { type: EBridgeEvent.InputNext }
  | { type: EBridgeEvent.InputExtra }
  | { type: EBridgeEvent.InputExtraRelease }
  | { type: EBridgeEvent.SavesChanged; files: TSaveFile[] }
  | { type: EBridgeEvent.ModsChanged; mods: TMod[] }
  | ({ type: EBridgeEvent.ModBrowserChanged } & TModBrowserState)
  | { type: EBridgeEvent.ModBrowserInstalled; name: string; version: string; error: string; manual: boolean }
  | { type: EBridgeEvent.ScreenshotsChanged; files: TScreenshot[] }
  | ({ type: EBridgeEvent.SetupChanged } & TSetupState)
  | { type: EBridgeEvent.ThemesChanged; themes: TTheme[] }
  | { type: EBridgeEvent.MenuOpen; screen: string }
  | { type: EBridgeEvent.MenuClose }
  | { type: EBridgeEvent.SettingChanged; id: string; value: TSettingValue }
  | ({ type: EBridgeEvent.InputSticks } & TSticks)
  | ({ type: EBridgeEvent.InputPadsChanged } & TPads)
  | { type: EBridgeEvent.SettingRebindResult; status: string; action: number; slot: number; displayName?: string }
  | ({ type: EBridgeEvent.TexturePacksChanged } & TTexturePacks)
  | { type: EBridgeEvent.UpdaterChanged; state: TUpdateState }
  | { type: EBridgeEvent.ReportChanged; state: TReportState; facts: TReportFacts }
  | { type: EBridgeEvent.Fps; fps: number }
  | { type: EBridgeEvent.FreecamState; active: boolean; x: number; y: number; z: number }
  | { type: EBridgeEvent.Phase; phase: string }
  | { type: EBridgeEvent.StartFailed; message: string }
  | { type: EBridgeEvent.ModToast; modId: string; title: string; detail: string; tone: EToastTone }
  | { type: EBridgeEvent.ControllerConnected; name: string; current: string }
  | { type: EBridgeEvent.ControllerDisconnected; name: string; current: string }
  | { type: EBridgeEvent.ScreenshotSaved; file: string }
  | { type: EBridgeEvent.ModUiPopupShow; modId: string }
  | { type: EBridgeEvent.ModUiPopupHide; modId: string }
  | { type: EBridgeEvent.ModUiPanelShow; modId: string }
  | { type: EBridgeEvent.ModUiPanelHide }
  | { type: EBridgeEvent.ModUiState; modId: string; state: string };

export type TControllerInfo = {
  connected: boolean;
  name: string;
};

export type TBootState = {
  phase: string;
  version: string;
  playStyleChosen: boolean;
};

export interface IBridgeQueries {
  [EBridgeQuery.SavesList]: { req: void; res: TSaveFile[] | null };
  [EBridgeQuery.ModsList]: { req: void; res: TMod[] };
  [EBridgeQuery.ModBrowserState]: { req: void; res: TModBrowserState };
  [EBridgeQuery.ScreenshotsList]: { req: void; res: TScreenshot[] };
  [EBridgeQuery.InputController]: { req: void; res: TControllerInfo };
  [EBridgeQuery.BootState]: { req: void; res: TBootState };
  [EBridgeQuery.SetupState]: { req: void; res: TSetupState };
  [EBridgeQuery.GamePlayTime]: { req: void; res: TPlayTime | null };
  [EBridgeQuery.InputPads]: { req: void; res: TPads };
  [EBridgeQuery.SettingsSchema]: { req: void; res: TSchemaCategory[] };
  [EBridgeQuery.SettingsValues]: { req: void; res: TSettingValues };
  [EBridgeQuery.TexturePacksList]: { req: void; res: TTexturePack[] };
  [EBridgeQuery.TexturePacksState]: { req: void; res: TTexturePackState };
  [EBridgeQuery.ThemesList]: { req: void; res: TTheme[] };
  [EBridgeQuery.ModUiPopupActive]: { req: void; res: { popups: string[] } };
  [EBridgeQuery.ModUiPopupBundle]: { req: { modId: string }; res: { ok: boolean; bundle: string } };
  [EBridgeQuery.ModUiPanelActive]: { req: void; res: { modId: string } };
  [EBridgeQuery.ModUiPanelBundle]: { req: { modId: string }; res: { ok: boolean; bundle: string } };
  [EBridgeQuery.ModUiState]: { req: { modId: string }; res: { state: string } };
  [EBridgeQuery.MapState]: { req: void; res: TMapState };
  [EBridgeQuery.MapStages]: { req: void; res: TMapStage[] };
  [EBridgeQuery.MapScan]: { req: { stage: string }; res: TMapScan };
  [EBridgeQuery.MapCutscenes]: { req: void; res: TMapCutscene[] };
  [EBridgeQuery.UpdaterState]: { req: void; res: TUpdateState };
  [EBridgeQuery.ReportState]: { req: void; res: TReportState };
  [EBridgeQuery.ReportFacts]: { req: void; res: TReportFacts };
  [EBridgeQuery.DisplayMetrics]: { req: void; res: TDisplayMetrics };
}

export type TBridge = CrBridge<TCommand, TEvent, IBridgeQueries>;
