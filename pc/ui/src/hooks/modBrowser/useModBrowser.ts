import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import type { TModBrowser } from "@/types/modBrowser";
import type { TShowToast } from "@/types/toast";
import { EToastTone } from "@/types/toast";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useUiSound } from "@/hooks";
import { useModBrowserState } from "./useModBrowserState";

export function useModBrowser(showToast: TShowToast): TModBrowser {
  const bridge = useAppBridge();
  const sound = useUiSound();
  const state = useModBrowserState();

  useBridgeEvent<TEvent>((event) => {
    if (event.type !== EBridgeEvent.ModBrowserInstalled) return;

    if (event.error) showToast(`Install failed: ${event.error}`, EToastTone.Warn);
    else if (event.manual) showToast(`${event.name} is already installed by hand`);
    else showToast(`${event.name} ${event.version} installed`, EToastTone.Success);
  });

  return {
    state,
    actions: {
      search: (query) => bridge.dispatch({ type: EDispatchType.ModBrowserSearch, ...query }),
      open: (slug) => bridge.dispatch({ type: EDispatchType.ModBrowserOpen, slug }),
      prefetch: (slug) => bridge.dispatch({ type: EDispatchType.ModBrowserPrefetch, slug }),
      enter: (text) => bridge.dispatch({ type: EDispatchType.ModBrowserEnter, text }),
      install: () => {
        sound.click();
        bridge.dispatch({ type: EDispatchType.ModBrowserInstall });
      },
      installLink: () => {
        sound.click();
        bridge.dispatch({ type: EDispatchType.ModBrowserInstallLink });
      },
      uninstall: (id) => {
        sound.click();
        bridge.dispatch({ type: EDispatchType.ModBrowserUninstall, id });
        showToast("Mod uninstalled", EToastTone.Success);
      },
      dismissLink: () => bridge.dispatch({ type: EDispatchType.ModBrowserDismissLink }),
    },
  };
}
