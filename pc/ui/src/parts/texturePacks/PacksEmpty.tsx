import type { TRowButton } from "@/types/buttons";
import type { TTexturePacksLayout } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { EmptyState } from "@/components/panels/EmptyState";
import { Panel } from "@/components/panels/Panel";
import "./packsEmpty.css";

export interface IPacksEmptyProps {
  layout: TTexturePacksLayout;
  focus: number | null;
  onFocus: (index: number) => void;
  onPress: (index: number) => void;
}

const buttons: readonly TRowButton[] = [{ label: "Open Folder" }, { label: "Reload Packs" }];

export function PacksEmpty({ layout, focus, onFocus, onPress }: IPacksEmptyProps) {
  const { px } = useUiScale();

  return (
    <Panel box={layout.list}>
      <EmptyState
        box={layout.listBody}
        title="No Texture Packs"
        body="Place texture pack folders inside texturepacks, then reload to use them."
      >
        <box className="packsEmptyActions" style={{ marginTop: px(26) }}>
          <ButtonRow
            buttons={buttons}
            buttonWidth={px(260)}
            height={layout.buttonHeight}
            gap={layout.buttonGap}
            font={layout.buttonFont}
            focus={focus}
            onFocus={onFocus}
            onPress={onPress}
          />
        </box>
      </EmptyState>
    </Panel>
  );
}
