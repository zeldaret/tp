import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { MapLoaderProvider } from "./mapLoader/MapLoaderProvider";
import { MapLoaderContent } from "./mapLoader/MapLoaderContent";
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

  return (
    <box className="pauseMapLoaderPanel" onClick={(event) => event.stopPropagation()}>
      <Panel box={box} title="Map Loader">
        <MapLoaderProvider>
          <box className="pauseMapLoaderBody" style={{ width: body.width, height: body.height }}>
            <MapLoaderContent layout={layout} onClose={onClose} />
          </box>
        </MapLoaderProvider>
      </Panel>
    </box>
  );
}
