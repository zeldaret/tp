import { ERoute } from "@/types/router";
import type { TRouteScreen } from "@/types/router";
import { BugReport } from "@/screens/bugReport/BugReport";
import { Crash } from "@/screens/crash/Crash";
import { FirstRun } from "@/screens/firstRun/FirstRun";
import { MainMenu } from "@/screens/mainMenu/MainMenu";
import { ModBrowser } from "@/screens/modBrowser/ModBrowser";
import { ModsPacks } from "@/screens/modsPacks/ModsPacks";
import { Pause } from "@/screens/pause/Pause";
import { PauseScreenshots } from "@/screens/pauseScreenshots/PauseScreenshots";
import { FreecamMenu } from "@/screens/freecam/FreecamMenu";
import { PauseSettings } from "@/screens/pauseSettings/PauseSettings";
import { PressStart } from "@/screens/pressStart/PressStart";
import { RainfallSplash } from "@/screens/rainfallSplash/RainfallSplash";
import { Saves } from "@/screens/saves/Saves";
import { Screenshots } from "@/screens/screenshots/Screenshots";
import { Settings } from "@/screens/settings/Settings";
import { Setup } from "@/screens/setup/Setup";
import { StudioSplash } from "@/screens/studioSplash/StudioSplash";
import { UpdatePrompt } from "@/screens/updatePrompt/UpdatePrompt";
import { Updates } from "@/screens/updates/Updates";

export const ROUTES: readonly TRouteScreen[] = [
  { route: ERoute.Crash, screen: Crash },
  { route: ERoute.Rainfall, screen: RainfallSplash },
  { route: ERoute.Setup, screen: Setup },
  { route: ERoute.Studio, screen: StudioSplash },
  { route: ERoute.UpdatePrompt, screen: UpdatePrompt },
  { route: ERoute.FirstRun, screen: FirstRun },
  { route: ERoute.MainMenu, screen: MainMenu },
  { route: ERoute.Saves, screen: Saves },
  { route: ERoute.Settings, screen: Settings },
  { route: ERoute.Mods, screen: ModsPacks },
  { route: ERoute.ModBrowser, screen: ModBrowser },
  { route: ERoute.Updates, screen: Updates },
  { route: ERoute.BugReport, screen: BugReport },
  { route: ERoute.Screenshots, screen: Screenshots },
  { route: ERoute.Title, screen: PressStart },
  { route: ERoute.Pause, screen: Pause },
  { route: ERoute.PauseSettings, screen: PauseSettings },
  { route: ERoute.PauseScreenshots, screen: PauseScreenshots },
  { route: ERoute.Freecam, screen: FreecamMenu },
];
