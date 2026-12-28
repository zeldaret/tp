import type { ComponentType } from "react";

export enum ERoute {
  Rainfall = "rainfall",
  Crash = "crash",
  Setup = "setup",
  Studio = "studio",
  UpdatePrompt = "updatePrompt",
  FirstRun = "firstRun",
  Title = "title",
  MainMenu = "menu",
  Saves = "saves",
  Pause = "pause",
  Settings = "settings",
  PauseSettings = "pauseSettings",
  Freecam = "freecam",
  Mods = "mods",
  ModBrowser = "modBrowser",
  Updates = "updates",
  BugReport = "bugReport",
  Screenshots = "screenshots",
  PauseScreenshots = "pauseScreenshots",
  Game = "game",
}

export enum EMenuScreen {
  Main = "/main",
  Pause = "/pause",
  Freecam = "/freecam",
}

export type TRouteScreen = {
  route: ERoute;
  screen: ComponentType;
};

export type TRouterState = {
  route: ERoute;
  leaving: ERoute | null;
  from: ERoute | null;
};

export type TNavigation = {
  go: (next: ERoute) => void;
  replace: (next: ERoute) => void;
  settle: () => void;
};

export type TRouter = TNavigation & {
  route: ERoute;
  from: ERoute | null;
  inGame: boolean;
  leaving: boolean;
  entering: boolean;
};
