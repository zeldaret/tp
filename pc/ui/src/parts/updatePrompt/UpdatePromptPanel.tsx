import { EUpdatePhase } from "@/types/updates";
import type { TUpdateButton, TUpdatePromptLayout, TUpdateState } from "@/types/updates";
import { useUiScale } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { ReleaseEntry } from "@/parts/updates/ReleaseEntry";
import { UpdateProgress } from "@/parts/updates/UpdateProgress";
import { updateHeadline } from "@/utils/updates/updateHeadline";
import "./updatePromptPanel.css";

export interface IUpdatePromptPanelProps {
  layout: TUpdatePromptLayout;
  state: TUpdateState | null;
  buttons: readonly TUpdateButton[];
  focus: number;
  onFocus: (index: number) => void;
  onPress: (index: number) => void;
}

export function UpdatePromptPanel({ layout, state, buttons, focus, onFocus, onPress }: IUpdatePromptPanelProps) {
  const { px } = useUiScale();
  const headline = updateHeadline(state);
  const transferring = state?.phase === EUpdatePhase.Downloading || state?.phase === EUpdatePhase.Installing;
  const { head, notes, footer } = layout;
  const latest = state?.latest;

  return (
    <Panel box={layout.panel} title="Update Available">
      <box className="updatePromptHead" style={head}>
        <text className="updatePromptTitle" style={{ fontSize: layout.titleFont }}>
          {headline.title}
        </text>
        <text className="updatePromptDetail" style={{ fontSize: layout.font, marginTop: px(10), width: head.width }}>
          {headline.detail}
        </text>
      </box>
      {latest && (
        <List box={notes} gap={0}>
          {(rowWidth) => <ReleaseEntry release={latest} width={rowWidth} font={layout.font} installed={false} />}
        </List>
      )}
      <box className="updatePromptFooter" style={footer}>
        {state && transferring && (
          <UpdateProgress
            width={footer.width}
            height={layout.barHeight}
            font={Math.round(layout.font * 0.85)}
            received={state.phase === EUpdatePhase.Installing ? state.total : state.received}
            total={state.total}
          />
        )}
        <box className="updatePromptActions">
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
