import type { TRowButton } from "@/types/buttons";
import { EMenuKey } from "@/types/input";
import type { TSavesLayout } from "@/types/saves";
import { useMenuKeys, useUiScale } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { EmptyState } from "@/components/panels/EmptyState";
import "./emptySaves.css";

const actions: readonly TRowButton[] = [{ label: "Open Folder" }];

export interface IEmptySavesProps {
  layout: TSavesLayout;
  onOpenFolder: () => void;
  onBack: () => void;
}

// This state should be impossible. Edgecase

export function EmptySaves({ layout, onOpenFolder, onBack }: IEmptySavesProps) {
  const { px } = useUiScale();

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) onBack();
    else if (key === EMenuKey.Confirm) onOpenFolder();
  });

  return (
    <EmptyState
      box={layout.content}
      title="No Quest Logs Found"
      body="There are no save files. Start a new game to create one"
    >
      <box className="emptySavesActions" style={{ marginTop: px(32) }}>
        <ButtonRow
          buttons={actions}
          buttonWidth={px(280)}
          height={layout.buttonHeight}
          gap={0}
          font={layout.buttonFont}
          focus={0}
          onFocus={() => undefined}
          onPress={onOpenFolder}
        />
      </box>
    </EmptyState>
  );
}
