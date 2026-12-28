import { useState } from "react";
import type { CrElement } from "@getcreact/creact";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TCrashInfo, TCrashLayout, TReportButton } from "@/types/report";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { ScrollBar } from "@/components/lists/ScrollBar";
import { ReportLink } from "@/parts/report/ReportLink";
import { clamp } from "@/utils/math/clamp";
import { panelBody } from "@/utils/panels/panelBody";
import { scrollViewBy } from "@/utils/lists/scrollViewBy";
import { joinFacts } from "@/utils/report/joinFacts";
import { CrashSheet } from "./CrashSheet";
import "./crashDetails.css";

export interface ICrashDetailsProps {
  layout: TCrashLayout;
  crash: TCrashInfo | null;
  onOpenFolder: (() => void) | null;
  onClose: () => void;
}

export function CrashDetails({ layout, crash, onOpenFolder, onClose }: ICrashDetailsProps) {
  const ui = useUiScale();
  const { px } = ui;
  const sound = useUiSound();
  const [view, setView] = useState<CrElement | null>(null);
  const body = panelBody(ui, layout.details, true);
  const { sheetFont, noteFont, traceFont, linkHeight } = layout;
  const barWidth = px(20);
  const traceWidth = body.width - barWidth - px(14);
  const traceHeight = body.height - linkHeight - px(14);
  const lineHeight = Math.round(traceFont * 1.55);
  const lines = (crash?.details ?? "").split(/\r?\n/);

  const close = (): void => {
    sound.click();
    onClose();
  };

  const buttons: TReportButton[] = [...(onOpenFolder ? [{ label: "Open Report Folder", onPress: onOpenFolder }] : []), { label: "Done", onPress: close }];
  const [focus, setFocus] = useState(buttons.length - 1);

  const focusOn = (index: number): void => {
    if (index === focus) return;

    sound.hover();
    setFocus(index);
  };

  useMenuKeys(
    true,
    (key) => {
      if (key === EMenuKey.Up) scrollViewBy(view, -lineHeight * 3);
      else if (key === EMenuKey.Down) scrollViewBy(view, lineHeight * 3);
      else if (key === EMenuKey.Left) focusOn(clamp(focus - 1, 0, buttons.length - 1));
      else if (key === EMenuKey.Right) focusOn(clamp(focus + 1, 0, buttons.length - 1));
      else if (key === EMenuKey.Back) close();
      else if (key === EMenuKey.Confirm) buttons[focus]?.onPress();
    },
    EKeyLayer.Dialog,
  );

  return (
    <CrashSheet box={layout.details} title="Details" onClose={close}>
      <box className="crashDetails" style={{ width: body.width, height: body.height }}>
        <box ref={setView} className="crashDetailsView" style={{ width: traceWidth, height: traceHeight }}>
          <box className="crashDetailsText" style={{ width: traceWidth }}>
            {crash?.summary && (
              <text className="crashDetailsSummary" style={{ fontSize: sheetFont, width: traceWidth, lineHeight: `${Math.round(sheetFont * 1.4)}px` }}>
                {crash.summary}
              </text>
            )}
            <text className="crashDetailsFacts" style={{ fontSize: noteFont, width: traceWidth, lineHeight: `${Math.round(noteFont * 1.4)}px`, marginBottom: px(12) }}>
              {joinFacts([crash?.exception, crash?.system])}
            </text>
            {lines.map((line, index) => (
              <text key={index} className="crashDetailsLine" style={{ fontSize: traceFont, width: traceWidth, minHeight: lineHeight, lineHeight: `${lineHeight}px` }}>
                {line}
              </text>
            ))}
          </box>
        </box>
        <box className="crashDetailsBar" style={{ left: body.width - barWidth }}>
          <ScrollBar view={view} width={barWidth} height={traceHeight} />
        </box>
        <box className="crashDetailsFoot" style={{ width: body.width, height: linkHeight }}>
          {buttons.map((button, index) => (
            <ReportLink key={button.label} height={linkHeight} font={sheetFont} label={button.label} selected={focus === index} onHover={() => focusOn(index)} onPress={button.onPress} />
          ))}
        </box>
      </box>
    </CrashSheet>
  );
}
