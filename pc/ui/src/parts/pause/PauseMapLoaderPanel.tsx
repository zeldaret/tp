import { useState } from "react";
import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { EMapLoaderTab } from "@/types/mapLoader";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { Panel } from "@/components/panels/Panel";
import { TabBar } from "@/components/tabs/TabBar";
import { panelBody } from "@/utils/panels/panelBody";
import { MapLoaderProvider } from "./mapLoader/MapLoaderProvider";
import { MapStagesTab } from "./mapLoader/MapStagesTab";
import { MapCutscenesTab } from "./mapLoader/MapCutscenesTab";
import { MapCustomWarp } from "./mapLoader/MapCustomWarp";
import { MapCutscenePlay } from "./mapLoader/MapCutscenePlay";
import { MapNotice } from "./mapLoader/MapNotice";
import { mapLoaderTabs } from "./mapLoader/mapLoaderTabs";
import { pauseMapLoaderLayout } from "./pauseMapLoaderLayout";
import "./pauseMapLoaderPanel.css";

export interface IPauseMapLoaderPanelProps {
  box: TBox;
  onClose: () => void;
}

export function PauseMapLoaderPanel({ box, onClose }: IPauseMapLoaderPanelProps) {
  const ui = useUiScale();
  const body = panelBody(ui, box, true);
  const layout = pauseMapLoaderLayout(ui, { left: 0, top: 0, width: body.width, height: body.height });
  const sound = useUiSound();
  const [tab, setTab] = useState(EMapLoaderTab.Stages);

  const switchTab = (next: EMapLoaderTab): void => {
    if (next === tab) return;

    sound.hover();
    setTab(next);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) onClose();
    else if (key === EMenuKey.Prev) switchTab(EMapLoaderTab.Stages);
    else if (key === EMenuKey.Next) switchTab(EMapLoaderTab.Cutscenes);
  });

  return (
    <box className="pauseMapLoaderPanel" onClick={(event) => event.stopPropagation()}>
      <Panel box={box} title="Map Loader">
        <MapLoaderProvider>
          <box className="pauseMapLoaderBody" style={{ width: body.width, height: body.height }}>
            <TabBar box={layout.tabs} font={layout.tabFont} labels={mapLoaderTabs} selectedIndex={tab} focused onSelect={switchTab} />
            {tab === EMapLoaderTab.Stages ? <MapStagesTab layout={layout} /> : <MapCutscenesTab layout={layout} />}
            <MapNotice box={layout.notice} font={Math.round(layout.font * 0.82)} />
            {tab === EMapLoaderTab.Stages ? <MapCustomWarp layout={layout} /> : <MapCutscenePlay layout={layout} />}
          </box>
        </MapLoaderProvider>
      </Panel>
    </box>
  );
}
