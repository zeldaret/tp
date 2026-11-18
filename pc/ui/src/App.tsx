import { FpsCounter } from "@/components/fps/FpsCounter";
import { MusicProvider } from "@/engine/MusicProvider";
import { UiScaleProvider } from "@/engine/UiScaleProvider";
import { Router } from "@/router/Router";

export function App() {
  return (
    <UiScaleProvider>
      <MusicProvider>
        <Router />
        <FpsCounter />
      </MusicProvider>
    </UiScaleProvider>
  );
}
