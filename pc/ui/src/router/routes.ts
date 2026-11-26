import { ERoute } from "@/types/router";
import type { TRouteScreen } from "@/types/router";
import { FirstRun } from "@/screens/firstRun/FirstRun";
import { MainMenu } from "@/screens/mainMenu/MainMenu";
import { ModsPacks } from "@/screens/modsPacks/ModsPacks";
import { Pause } from "@/screens/pause/Pause";
import { FreecamMenu } from "@/screens/freecam/FreecamMenu";
import { PauseSettings } from "@/screens/pauseSettings/PauseSettings";
import { PressStart } from "@/screens/pressStart/PressStart";
import { RainfallSplash } from "@/screens/rainfallSplash/RainfallSplash";
import { Saves } from "@/screens/saves/Saves";
import { Settings } from "@/screens/settings/Settings";
import { Setup } from "@/screens/setup/Setup";
import { StudioSplash } from "@/screens/studioSplash/StudioSplash";

export const ROUTES: readonly TRouteScreen[] = [
  { route: ERoute.Rainfall, screen: RainfallSplash },
  { route: ERoute.Setup, screen: Setup },
  { route: ERoute.Studio, screen: StudioSplash },
  { route: ERoute.FirstRun, screen: FirstRun },
  { route: ERoute.MainMenu, screen: MainMenu },
  { route: ERoute.Saves, screen: Saves },
  { route: ERoute.Settings, screen: Settings },
  { route: ERoute.Mods, screen: ModsPacks },
  { route: ERoute.Title, screen: PressStart },
  { route: ERoute.Pause, screen: Pause },
  { route: ERoute.PauseSettings, screen: PauseSettings },
  { route: ERoute.Freecam, screen: FreecamMenu },
];
