import { useState } from "react";
import { getMaxScroll, scrollTo } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { useMenuKeys, useUiScale } from "@/hooks";
import { useModPanel } from "@/hooks/mods/useModPanel";
import { Backdrop } from "@/components/backgrounds/Backdrop";
import { PageFrame } from "@/components/page/PageFrame";
import { ScrollBar } from "@/components/lists/ScrollBar";
import { installModUi } from "@/utils/modUi/installModUi";
import { setModUiLayout } from "@/utils/modUi/setModUiLayout";
import { modPanelLayout } from "./modPanelLayout";
import "./modPanel.css";

const legend: readonly TLegendEntry[] = [{ key: EMenuKey.Back, label: "Close" }];

export function ModPanelHost() {
  const ui = useUiScale();
  const { panel, state, emit, close } = useModPanel();
  const [scrollView, setScrollView] = useState<CrElement | null>(null);

  useMenuKeys(
    panel !== null,
    (key) => {
      if (key === EMenuKey.Back) close();
      else installModUi().input.handler?.(key);
    },
    EKeyLayer.Dialog,
  );

  if (!panel) return null;

  const layout = modPanelLayout(ui);
  setModUiLayout(layout.content);
  installModUi().input.reveal = (ratio) => {
    if (scrollView) scrollTo(scrollView, Math.max(0, Math.min(1, ratio)) * getMaxScroll(scrollView));
  };

  return (
    <box className="modPanelShade" style={{ width: ui.screen.width, height: ui.screen.height }} onClick={(event) => event.stopPropagation()}>
      <Backdrop screen={ui.screen} />
      <PageFrame title={panel.title} legend={legend} onBack={close}>
        <box className="modPanelContent" style={{ left: layout.box.left, top: layout.box.top, width: layout.box.width, height: layout.box.height }}>
          <box className="modPanelScrollView" style={{ width: layout.viewWidth, height: layout.contentHeight }} ref={setScrollView}>
            <box className="modPanelScrollContent" style={{ width: layout.viewWidth }}>
              <panel.Panel modId={panel.modId} state={state} emit={emit} />
            </box>
          </box>
          <box className="modPanelScrollBar" style={{ left: layout.viewWidth + layout.barGap, top: 0 }}>
            <ScrollBar view={scrollView} width={layout.barWidth} height={layout.contentHeight} />
          </box>
        </box>
      </PageFrame>
    </box>
  );
}
