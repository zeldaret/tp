import { useCallback, useEffect, useRef, useState, type ComponentType } from "react";
import React from "react";
import type { CrNodeHandle } from "creact";
import { useBridgeEvent } from "creact";
import { useAppBridge } from "@/bridge/useAppBridge";
import { EBridgeEvent, EBridgeQuery, EDispatchType } from "@/types/bridge";
import type { TEvent } from "@/types/bridge";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { ScrollBar } from "@/components/lists/ScrollBar";
import { bindModReact } from "@/utils/modUi/bindModReact";
import { evalModBundle } from "@/utils/modUi/evalModBundle";
import { parseModState } from "@/utils/modUi/parseModState";
import { setModUiLayout } from "@/modUi";
import { modPanelLayout } from "./modPanelLayout";
import "./modPanel.css";

bindModReact(React);

type TPanelProps = {
  modId: string;
  state: Record<string, unknown>;
  emit: (action: string, data?: Record<string, unknown>) => void;
};

export function ModPanelHost() {
  const bridge = useAppBridge();
  const ui = useUiScale();
  const sound = useUiSound();
  const [modId, setModId] = useState<string | null>(null);
  const [title, setTitle] = useState("");
  const [Panel, setPanel] = useState<ComponentType<TPanelProps> | null>(null);
  const [state, setState] = useState<Record<string, unknown>>({});
  const [closeHover, setCloseHover] = useState(false);
  const [scrollView, setScrollView] = useState<CrNodeHandle | null>(null);
  const modIdRef = useRef(modId);
  modIdRef.current = modId;

  const clear = useCallback(() => {
    setModId(null);
    setPanel(null);
    setTitle("");
    setState({});
    setCloseHover(false);
    setScrollView(null);
  }, []);

  const emit = useCallback(
    (action: string, data?: Record<string, unknown>) => {
      const id = modIdRef.current;
      if (id) bridge.dispatch({ type: EDispatchType.ModUiEmit, modId: id, action, data });
    },
    [bridge],
  );

  const close = useCallback(() => {
    sound.click();
    clear();
    bridge.dispatch({ type: EDispatchType.ModUiHide });
  }, [bridge, clear, sound]);

  const loadBundle = useCallback(
    async (id: string) => {
      try {
        const res = await bridge.query(EBridgeQuery.ModUiPanelBundle, { modId: id });
        if (!res?.ok || !res.bundle) return;

        const entry = evalModBundle(res.bundle, id, "panel");
        if (!entry) return;

        setTitle(entry.title ?? id);
        setPanel(() => entry.Panel);
        setModId(id);

        const stateRes = await bridge.query(EBridgeQuery.ModUiState, { modId: id });
        setState(parseModState(stateRes?.state));
      } catch {
        clear();
      }
    },
    [bridge, clear],
  );

  useEffect(() => {
    void bridge.query(EBridgeQuery.ModUiPanelActive, undefined as any).then((res) => {
      if (res?.modId) void loadBundle(res.modId);
    });
  }, [bridge, loadBundle]);

  useBridgeEvent<TEvent>((event) => {
    if (event.type === EBridgeEvent.ModUiPanelShow) void loadBundle(event.modId);
    else if (event.type === EBridgeEvent.ModUiPanelHide) clear();
    else if (event.type === EBridgeEvent.ModUiState && event.modId === modIdRef.current) {
      setState(parseModState(event.state));
    }
  });

  useMenuKeys(
    modId != null,
    (key) => {
      if (key === EMenuKey.Back) close();
    },
    EKeyLayer.Dialog,
  );

  if (!modId || !Panel) return null;

  const layout = modPanelLayout(ui);
  setModUiLayout({ width: layout.viewWidth, height: layout.contentHeight, scale: layout.scale });

  return (
    <box className="modPanelShade" style={{ width: layout.shade.width, height: layout.shade.height }} onClick={(event) => event.stopPropagation()}>
      <box className="modPanelCard" style={{ left: layout.card.left, top: layout.card.top, width: layout.card.width, height: layout.card.height }}>
        <box
          className="modPanelBody"
          style={{
            width: layout.card.width,
            height: layout.card.height,
            paddingTop: layout.pad,
            paddingBottom: layout.pad,
            paddingLeft: layout.pad,
            paddingRight: layout.pad,
          }}
        >
          <box className="modPanelHeader" style={{ width: layout.contentWidth, height: layout.headerHeight, marginBottom: layout.headerGap }}>
            <text className="modPanelTitle" style={{ fontSize: layout.titleFont }}>
              {title}
            </text>
            <box className="modPanelClose" onPointerLeave={() => setCloseHover(false)}>
              <FrameButton
                width={layout.closeWidth}
                height={layout.closeHeight}
                font={layout.closeFont}
                label="CLOSE"
                selected={closeHover}
                onHover={() => setCloseHover(true)}
                onPress={close}
              />
            </box>
          </box>
          <box className="modPanelContent" style={{ width: layout.contentWidth, height: layout.contentHeight }}>
            <box className="modPanelScrollView" style={{ width: layout.viewWidth, height: layout.contentHeight }} ref={setScrollView}>
              <box className="modPanelScrollContent" style={{ width: layout.viewWidth }}>
                <Panel modId={modId} state={state} emit={emit} />
              </box>
            </box>
            <box className="modPanelScrollBar" style={{ left: layout.viewWidth + layout.barGap, top: 0 }}>
              <ScrollBar view={scrollView} width={layout.barWidth} height={layout.contentHeight} />
            </box>
          </box>
        </box>
      </box>
    </box>
  );
}
