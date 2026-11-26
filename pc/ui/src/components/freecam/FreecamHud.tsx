import { useState } from "react";
import { useBridgeEvent } from "creact";
import { EBridgeEvent } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { useFreecamActive, useSettings } from "@/hooks";
import { freecamSettings } from "@/utils/settings/freecamSettings";
import { FreecamPanel } from "./FreecamPanel";

export function FreecamHud() {
  const active = useFreecamActive();
  const settings = freecamSettings(useSettings());
  const [menuOpen, setMenuOpen] = useState(false);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.MenuOpen) setMenuOpen(true);
    else if (event.type === EBridgeEvent.MenuClose) setMenuOpen(false);
  });

  const hidden = Boolean(settings.values["freecam.hide_panel"]);
  if (!active || menuOpen || hidden) return null;

  return <FreecamPanel settings={settings} focus={null} hint="Tab or D-Pad Left: edit settings" />;
}
