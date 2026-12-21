import type { TRowButton } from "@/types/buttons";
import { EMenuKey } from "@/types/input";
import type { TScreenshotsLayout } from "@/types/screenshots";
import { useMenuKeys, useUiScale } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { EmptyState } from "@/components/panels/EmptyState";
import "./emptyScreenshots.css";

const actions: readonly TRowButton[] = [{ label: "Open Folder" }];

export interface IEmptyScreenshotsProps {
  layout: TScreenshotsLayout;
  onOpenFolder: () => void;
  onBack: () => void;
}

export function EmptyScreenshots({ layout, onOpenFolder, onBack }: IEmptyScreenshotsProps) {
  const { px } = useUiScale();

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) onBack();
    else if (key === EMenuKey.Confirm) onOpenFolder();
  });

  return (
    <EmptyState box={layout.content} title="No Screenshots Yet" body="Press F12 or Print Screen while playing to capture a screenshot">
      <box className="emptyScreenshotsActions" style={{ marginTop: px(32) }}>
        <ButtonRow
          buttons={actions}
          buttonWidth={layout.buttonWidth}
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
