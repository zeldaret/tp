import type { EMenuKey } from "./input";
import type { TBox } from "./layout";

export enum ELoad {
  Idle = "idle",
  Loading = "loading",
  Ready = "ready",
  Failed = "failed",
}

export enum EInstallPhase {
  Idle = "idle",
  Downloading = "downloading",
  Done = "done",
  Failed = "failed",
}

export enum ECompatibility {
  Compatible = "compatible",
  NeedsNewerGame = "needsNewerGame",
  Unknown = "unknown",
}

export enum ELinkKind {
  Mod = "mod",
  Code = "code",
  Archive = "archive",
}

export enum ECatalogModStatus {
  Available = "available",
  Installing = "installing",
  Installed = "installed",
  Outdated = "outdated",
  Manual = "manual",
}

export type TModImage = {
  url: string;
  width: number;
  height: number;
};

export type TImageSize = {
  width: number;
  height: number;
};

export type TCatalogMod = {
  slug: string;
  name: string;
  summary: string;
  author: string;
  category: string;
  labels: string[];
  latestVersion: string;
  gameCode: string;
  downloads: number;
  likes: number;
  adult: boolean;
  official: boolean;
  cover: TModImage;
  updatedAt: string;
  pageUrl: string;
};

export type TCatalogVersion = {
  version: string;
  releasedAt: string;
  changelog: string[];
  fileName: string;
  fileSize: number;
  gameVersion: string;
  compatibility: ECompatibility;
};

export type TCatalogDetail = TCatalogMod & {
  description: string[];
  requirements: string[];
  gallery: TModImage[];
  license: string;
  sourceUrl: string;
  createdAt: string;
  views: number;
  versions: TCatalogVersion[];
};

export type TCatalogQuery = {
  text: string;
  category: string;
  labels: string[];
  official: boolean;
  sort: string;
  page: number;
  perPage: number;
};

export type TCatalogListing = {
  load: ELoad;
  error: string;
  query: TCatalogQuery;
  mods: TCatalogMod[];
  page: number;
  totalPages: number;
  total: number;
};

export type TFilterOption = {
  slug: string;
  name: string;
  modCount: number;
};

export type TCatalogDetailState = {
  load: ELoad;
  error: string;
  slug: string;
  mod: TCatalogDetail | null;
};

export type TCatalogInstall = {
  phase: EInstallPhase;
  target: string;
  name: string;
  received: number;
  total: number;
  error: string;
};

export type TCatalogInstalled = {
  slug: string;
  id: string;
  version: string;
  enabled: boolean;
  manual: boolean;
};

export type TCatalogLink = {
  kind: ELinkKind;
  value: string;
  verified: boolean;
};

export type TModBrowserState = {
  online: boolean;
  gameVersion: string;
  siteUrl: string;
  listing: TCatalogListing;
  categories: TFilterOption[];
  labels: TFilterOption[];
  detail: TCatalogDetailState;
  install: TCatalogInstall;
  installs: TCatalogInstalled[];
  link: TCatalogLink | null;
};

export type TCatalogRow = {
  mod: TCatalogMod;
  status: ECatalogModStatus;
};

export type TCatalogMessage = {
  title: string;
  body: string;
};

export type TDetailRow = {
  label: string;
  value: string;
};

export type TCatalogOption = {
  value: string;
  label: string;
};

export type TModBrowserActions = {
  search: (query: TCatalogQuery) => void;
  open: (slug: string) => void;
  prefetch: (slug: string) => void;
  enter: (text: string) => void;
  install: () => void;
  installLink: () => void;
  uninstall: (id: string) => void;
  dismissLink: () => void;
};

export type TModBrowser = {
  state: TModBrowserState | null;
  actions: TModBrowserActions;
};

export type TBrowseFilters = {
  search: { text: string; setText: (text: string) => void; submit: () => void };
  category: { selected: string; select: (slug: string) => void };
  labels: { selected: string[]; toggle: (slug: string) => void };
  official: { on: boolean; toggle: () => void };
  sort: { label: string; cycle: () => void };
  turnPage: (delta: number) => void;
};

export enum EBrowseView {
  Grid = "grid",
  Mod = "mod",
  Link = "link",
}

export enum EBrowseZone {
  Search = "search",
  Categories = "categories",
  Toolbar = "toolbar",
  Grid = "grid",
  Pager = "pager",
}

export enum ESearchItem {
  Search = 0,
  Code = 1,
}

export enum EToolbarItem {
  Sort = 0,
  Labels = 1,
  Official = 2,
}

export enum EPagerItem {
  Previous = 0,
  Next = 1,
}

export type TBrowseFocusCounts = {
  categories: number;
  cards: number;
  columns: number;
};

export type TBrowseFocusActions = {
  press: (zone: EBrowseZone, index: number) => void;
  turnPage: (delta: number) => void;
};

export type TBrowseFocus = {
  zone: EBrowseZone;
  indexOf: (zone: EBrowseZone) => number;
  focus: (zone: EBrowseZone, index: number) => void;
  handleKey: (key: EMenuKey) => void;
};

export type TModBrowserLayout = {
  header: TBox;
  code: TBox;
  search: TBox;
  categories: TBox;
  toolbar: TBox;
  grid: TBox;
  pager: TBox;
  modMain: TBox;
  modSide: TBox;
  showHeader: boolean;
  showStatus: boolean;
  showQr: boolean;
  columns: number;
  rows: number;
  cardWidth: number;
  cardHeight: number;
  coverWidth: number;
  coverHeight: number;
  gap: number;
  categoryHeight: number;
  chipHeight: number;
  chipRadius: number;
  pagerButtonWidth: number;
  pagerGap: number;
  font: number;
  smallFont: number;
  searchFont: number;
  titleFont: number;
  buttonHeight: number;
  uninstallHeight: number;
  qrSize: number;
};
