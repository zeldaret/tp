import type { TSetupLayout } from "@/types/setup";
import { useUiScale } from "@/hooks";
import "./setupPathField.css";

export interface ISetupPathFieldProps {
  width: number;
  path: string;
  failed: boolean;
  layout: TSetupLayout;
}

export function SetupPathField({ width, path, failed, layout }: ISetupPathFieldProps) {
  const { px } = useUiScale();
  const pad = px(22);

  return (
    <box className="setupPathField" style={{ width }}>
      <text className="setupPathFieldLabel" style={{ fontSize: layout.fieldLabelFont, letterSpacing: px(3), marginBottom: px(10) }}>
        GAME IMAGE PATH
      </text>
      <box
        className={failed ? "setupPathFieldBox setupPathFieldBoxFailed" : "setupPathFieldBox"}
        style={{ width, height: layout.fieldHeight, borderRadius: px(6), paddingLeft: pad, paddingRight: pad }}
      >
        <text className={path ? "setupPathFieldValue" : "setupPathFieldValue setupPathFieldEmpty"} style={{ fontSize: layout.fieldFont, width: width - pad * 2 }}>
          {path || "No disc image chosen"}
        </text>
      </box>
    </box>
  );
}
