import { useState } from "react";
import { EMapLoaderTab } from "@/types/mapLoader";
import type { TMapLoaderLayout } from "@/types/mapLoader";
import { useUiSound } from "@/hooks";
import { useMapNavigation } from "@/hooks/mapLoader/useMapNavigation";
import { TabBar } from "@/components/tabs/TabBar";
import { MapStagesTab } from "./MapStagesTab";
import { MapCutscenesTab } from "./MapCutscenesTab";
import { MapCustomWarp } from "./MapCustomWarp";
import { MapCutscenePlay } from "./MapCutscenePlay";
import { MapNotice } from "./MapNotice";
import { mapLoaderTabs } from "./mapLoaderTabs";

export interface IMapLoaderContentProps {
  layout: TMapLoaderLayout;
  onClose: () => void;
}

export function MapLoaderContent({ layout, onClose }: IMapLoaderContentProps) {
  const sound = useUiSound();
  const [tab, setTab] = useState(EMapLoaderTab.Stages);
  const navigation = useMapNavigation(tab, setTab, onClose);

  const selectTab = (next: EMapLoaderTab): void => {
    if (next === tab) return;

    sound.hover();
    setTab(next);
  };

  const stagesShown = tab === EMapLoaderTab.Stages;

  return (
    <>
      <TabBar box={layout.tabs} font={layout.tabFont} labels={mapLoaderTabs} selectedIndex={tab} focused onSelect={selectTab} />
      {stagesShown ? <MapStagesTab layout={layout} navigation={navigation} /> : <MapCutscenesTab layout={layout} navigation={navigation} />}
      <MapNotice box={layout.notice} font={Math.round(layout.font * 0.82)} />
      {stagesShown ? <MapCustomWarp layout={layout} navigation={navigation} /> : <MapCutscenePlay layout={layout} navigation={navigation} />}
    </>
  );
}
