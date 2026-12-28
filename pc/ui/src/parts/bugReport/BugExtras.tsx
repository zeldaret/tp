import { EBugZone } from "@/types/report";
import type { TBugReportLayout, TReportFacts } from "@/types/report";
import { useUiScale } from "@/hooks";
import { CheckRow } from "@/parts/firstRun/CheckRow";
import { joinFacts } from "@/utils/report/joinFacts";
import "./bugExtras.css";

export interface IBugExtrasProps {
  layout: TBugReportLayout;
  facts: TReportFacts | null;
  includeScreenshot: boolean;
  includeLog: boolean;
  zone: EBugZone;
  onZone: (zone: EBugZone) => void;
  onToggleScreenshot: () => void;
  onToggleLog: () => void;
}

export function BugExtras({ layout, facts, includeScreenshot, includeLog, zone, onZone, onToggleScreenshot, onToggleLog }: IBugExtrasProps) {
  const { px } = useUiScale();
  const { screenshot, screenshotCheck, logCheck, factsFont, font } = layout;
  const mods = facts?.mods ?? 0;
  const lines = [
    joinFacts([facts?.place, facts?.version, mods > 0 ? `${mods} ${mods === 1 ? "mod" : "mods"}` : ""]),
    joinFacts([facts?.system, facts?.graphics]),
  ];

  return (
    <>
      {facts?.screenshot && (
        <image
          className={includeScreenshot ? "bugExtrasScreenshot" : "bugExtrasScreenshot bugExtrasScreenshotOff"}
          src={facts.screenshot}
          style={{ ...screenshot, borderRadius: px(6) }}
        />
      )}
      {facts?.screenshot && (
        <box className="bugExtrasSlot" style={screenshotCheck}>
          <CheckRow
            width={screenshotCheck.width}
            height={screenshotCheck.height}
            font={font}
            label="Include this screenshot"
            leading
            checked={includeScreenshot}
            focused={zone === EBugZone.Screenshot}
            onHover={() => onZone(EBugZone.Screenshot)}
            onToggle={onToggleScreenshot}
          />
        </box>
      )}
      <box className="bugExtrasSlot" style={logCheck}>
        <CheckRow
          width={logCheck.width}
          height={logCheck.height}
          font={font}
          label="Include the game log"
          leading
          checked={includeLog}
          focused={zone === EBugZone.Log}
          onHover={() => onZone(EBugZone.Log)}
          onToggle={onToggleLog}
        />
      </box>
      <box className="bugExtrasFacts" style={layout.facts}>
        {lines.map((line, index) => (
          <text key={index} className="bugExtrasFact" style={{ fontSize: factsFont, width: layout.facts.width, lineHeight: `${Math.round(factsFont * 1.5)}px` }}>
            {line}
          </text>
        ))}
      </box>
    </>
  );
}
