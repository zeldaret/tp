import { FreecamHud } from "@/components/freecam/FreecamHud";
import { FpsCounter } from "@/components/fps/FpsCounter";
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
        <FpsCounter />
        <FreecamHud />
      </MusicProvider>
    </UiScaleProvider>
  );
}
