import React from "react";
import type { TModUiKit } from "@/types/modUi";
import { FrameButton } from "@/components/buttons/FrameButton";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { Panel } from "@/components/panels/Panel";
import { TabBar } from "@/components/tabs/TabBar";
import { modUiClassNames, modUiColors, modUiFonts, modUiStyles } from "@/components/modPanel/modUiKit";
import { modGlobals } from "./modGlobals";

const designLayout = { width: 780, height: 560, scale: 1 };

export function installModUi(): TModUiKit {
  if (modGlobals.__CR_MOD_UI__) return modGlobals.__CR_MOD_UI__;

  const kit: TModUiKit = {
    colors: modUiColors,
    fonts: modUiFonts,
    classNames: modUiClassNames,
    styles: modUiStyles,
    layout: designLayout,
    input: { handler: null, reveal: null },
    components: { FrameButton, GoldSlab, Panel, TabBar },
  };
  modGlobals.__CREACT_REACT__ = React;
  modGlobals.React ??= React;
  modGlobals.__CR_MOD_UI__ = kit;
  return kit;
}
