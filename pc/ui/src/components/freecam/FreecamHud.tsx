import { useState } from "react";
import { useBridgeEvent } from "@getcreact/creact";
import { EBridgeEvent, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EFormFactor } from "@/types/engine";
import { useFreecamActive, useSettings, useUiScale, useUiSound } from "@/hooks";
import { useAppBridge } from "@/bridge/useAppBridge";
import { freecamSettings } from "@/utils/settings/freecamSettings";
import { FreecamPanel } from "./FreecamPanel";

const desktopHint = "Tab or D-Pad Left: edit settings";

export function FreecamHud() {
  const active = useFreecamActive();
  const bridge = useAppBridge();
  const sound = useUiSound();
  const { formFactor } = useUiScale();
  const settings = freecamSettings(useSettings());
  const [menuOpen, setMenuOpen] = useState(false);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.MenuOpen) setMenuOpen(true);
    else if (event.type === EBridgeEvent.MenuClose) setMenuOpen(false);
  });

  const hidden = Boolean(settings.values["freecam.hide_panel"]);
  if (!active || menuOpen || hidden) return null;

  if (formFactor !== EFormFactor.Phone) return <FreecamPanel settings={settings} hint={desktopHint} />;

  const openSettings = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.FreecamMenu });
  };

  return <FreecamPanel settings={settings} hint="" onSettings={openSettings} />;
}
