import { FreecamHud } from "@/components/freecam/FreecamHud";
import { FpsCounter } from "@/components/fps/FpsCounter";
import { ModPanelHost } from "@/components/modPanel/ModPanelHost";
import { ModPopupHost } from "@/components/modPopup/ModPopupHost";
import { MusicProvider } from "@/engine/MusicProvider";
import { UiScaleProvider } from "@/engine/UiScaleProvider";
import { Router } from "@/router/Router";

export function App() {
  return (
    <UiScaleProvider>
      <MusicProvider>
        <Router />
        <ModPopupHost />
        <ModPanelHost />
        <FpsCounter />
        <FreecamHud />
      </MusicProvider>
    </UiScaleProvider>
  );
}
