import { UiScaleProvider } from "@/engine/UiScaleProvider";
import { Router } from "@/router/Router";

export function App() {
  return (
    <UiScaleProvider>
      <Router />
    </UiScaleProvider>
  );
}
