import type { ComponentType } from "react";

export enum ERoute {
  Rainfall = "rainfall",
  Studio = "studio",
  Title = "title",
  Menu = "menu",
  Game = "game",
}

export type TRouteScreen = {
  route: ERoute;
  screen: ComponentType;
};

export type TRouterState = {
  route: ERoute;
  leaving: ERoute | null;
};

export type TNavigation = {
  go: (next: ERoute) => void;
  replace: (next: ERoute) => void;
  settle: () => void;
};

export type TRouter = TNavigation & {
  leaving: boolean;
  entering: boolean;
};
