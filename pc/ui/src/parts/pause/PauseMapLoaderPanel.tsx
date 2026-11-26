import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { MapLoaderProvider } from "./mapLoader/MapLoaderProvider";
import { MapHeader } from "./mapLoader/MapHeader";
import { MapCategoryTabs } from "./mapLoader/MapCategoryTabs";
import { MapSearch } from "./mapLoader/MapSearch";
import { MapStageList } from "./mapLoader/MapStageList";
import { MapRoomList } from "./mapLoader/MapRoomList";
import { MapCustomWarp } from "./mapLoader/MapCustomWarp";
import { pauseMapLoaderLayout } from "./pauseMapLoaderLayout";
import "./pauseMapLoaderPanel.css";

export interface IPauseMapLoaderPanelProps {
  box: TBox;
}

export function PauseMapLoaderPanel({ box }: IPauseMapLoaderPanelProps) {
  const ui = useUiScale();
  const body = panelBody(ui, box, true);
  const layout = pauseMapLoaderLayout(ui, { left: 0, top: 0, width: body.width, height: body.height });

  return (
    <box className="pauseMapLoaderPanel" onClick={(event) => event.stopPropagation()}>
      <Panel box={box} title="Map Loader">
        <MapLoaderProvider>
          <box className="pauseMapLoaderBody" style={{ width: body.width, height: body.height }}>
            <MapHeader box={layout.header} />
            <MapCategoryTabs box={layout.tabs} />
            <MapSearch box={layout.search} />
            <MapStageList layout={layout.stages} />
            <MapRoomList layout={layout.rooms} />
            <MapCustomWarp box={layout.footer} />
          </box>
        </MapLoaderProvider>
      </Panel>
    </box>
  );
}
