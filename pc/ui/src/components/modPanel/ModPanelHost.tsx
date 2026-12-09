import { useState } from "react";
import type { CrNodeHandle } from "creact";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { useMenuKeys, useUiScale } from "@/hooks";
import { useModPanel } from "@/hooks/mods/useModPanel";
import { FrameButton } from "@/components/buttons/FrameButton";
import { ScrollBar } from "@/components/lists/ScrollBar";
import { setModUiLayout } from "@/utils/modUi/setModUiLayout";
import { modPanelLayout } from "./modPanelLayout";
import "./modPanel.css";

export function ModPanelHost() {
  const ui = useUiScale();
  const { panel, state, emit, close } = useModPanel();
  const [closeHovered, setCloseHovered] = useState(false);
  const [scrollView, setScrollView] = useState<CrNodeHandle | null>(null);

  useMenuKeys(
    panel !== null,
    (key) => {
      if (key === EMenuKey.Back) close();
    },
    EKeyLayer.Dialog,
  );

  if (!panel) return null;

  const layout = modPanelLayout(ui);
  const { card } = layout;
  setModUiLayout(layout.content);

  return (
    <box className="modPanelShade" style={{ width: ui.screen.width, height: ui.screen.height }} onClick={(event) => event.stopPropagation()}>
      <box className="modPanelCard" style={{ left: card.left, top: card.top, width: card.width, height: card.height, padding: layout.pad }}>
        <box className="modPanelHeader" style={{ width: layout.contentWidth, height: layout.headerHeight, marginBottom: layout.headerGap }}>
          <text className="modPanelTitle" style={{ fontSize: layout.titleFont }}>
            {panel.title}
          </text>
          <box className="modPanelClose" onPointerLeave={() => setCloseHovered(false)}>
            <FrameButton
              width={layout.closeWidth}
              height={layout.closeHeight}
              font={layout.closeFont}
              label="CLOSE"
              selected={closeHovered}
              onHover={() => setCloseHovered(true)}
              onPress={close}
            />
          </box>
        </box>
        <box className="modPanelContent" style={{ width: layout.contentWidth, height: layout.contentHeight }}>
          <box className="modPanelScrollView" style={{ width: layout.viewWidth, height: layout.contentHeight }} ref={setScrollView}>
            <box className="modPanelScrollContent" style={{ width: layout.viewWidth }}>
              <panel.Panel modId={panel.modId} state={state} emit={emit} />
            </box>
          </box>
          <box className="modPanelScrollBar" style={{ left: layout.viewWidth + layout.barGap, top: 0 }}>
            <ScrollBar view={scrollView} width={layout.barWidth} height={layout.contentHeight} />
          </box>
        </box>
      </box>
    </box>
  );
}
