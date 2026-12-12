import { EUpdatePhase } from "@/types/updates";
import type { TBox } from "@/types/layout";
import type { TUpdateButton, TUpdatesLayout, TUpdateState } from "@/types/updates";
import { useUiScale } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { updateHeadline } from "@/utils/updates/updateHeadline";
import { UpdateProgress } from "./UpdateProgress";
import "./updateStatus.css";

export interface IUpdateStatusProps {
  box: TBox;
  layout: TUpdatesLayout;
  state: TUpdateState | null;
  buttons: readonly TUpdateButton[];
  focus: number;
  onFocus: (index: number) => void;
  onPress: (index: number) => void;
}

export function UpdateStatus({ box, layout, state, buttons, focus, onFocus, onPress }: IUpdateStatusProps) {
  const ui = useUiScale();
  const body = panelBody(ui, box, false);
  const headline = updateHeadline(state);
  const transferring = state?.phase === EUpdatePhase.Downloading || state?.phase === EUpdatePhase.Installing;

  return (
    <Panel box={box}>
      <box className="updateStatus" style={{ width: body.width, height: body.height }}>
        <text className="updateStatusTitle" style={{ fontSize: layout.titleFont, width: body.width }}>
          {headline.title}
        </text>
        <text className="updateStatusDetail" style={{ fontSize: layout.font, marginTop: ui.px(10), width: body.width }}>
          {headline.detail}
        </text>
        {state && transferring && (
          <box className="updateStatusProgress" style={{ marginTop: ui.px(36) }}>
            <UpdateProgress
              width={body.width}
              height={layout.barHeight}
              font={Math.round(layout.font * 0.85)}
              received={state.phase === EUpdatePhase.Installing ? state.total : state.received}
              total={state.total}
            />
          </box>
        )}
        <box className="updateStatusActions">
          <ButtonRow
            buttons={buttons}
            buttonWidth={layout.buttonWidth}
            height={layout.buttonHeight}
            gap={layout.buttonGap}
            font={layout.buttonFont}
            focus={buttons.length > 0 ? focus : null}
            onFocus={onFocus}
            onPress={onPress}
          />
        </box>
      </box>
    </Panel>
  );
}
