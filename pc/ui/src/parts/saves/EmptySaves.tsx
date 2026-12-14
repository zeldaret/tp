import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
import { EMenuKey } from "@/types/input";
import type { TSavesLayout } from "@/types/saves";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { EmptyState } from "@/components/panels/EmptyState";
import "./emptySaves.css";

const actions: readonly TRowButton[] = [{ label: "New Game" }, { label: "Open Folder" }];
const newGameAction = 0;

export interface IEmptySavesProps {
  layout: TSavesLayout;
  onNewGame: () => void;
  onOpenFolder: () => void;
  onBack: () => void;
}

// This state should be impossible. Edgecase

export function EmptySaves({ layout, onNewGame, onOpenFolder, onBack }: IEmptySavesProps) {
  const { px } = useUiScale();
  const sound = useUiSound();
  const [focus, setFocus] = useState(newGameAction);

  const focusOn = (next: number): void => {
    if (next === focus || !actions[next]) return;

    sound.hover();
    setFocus(next);
  };

  const press = (action: number): void => {
    if (action === newGameAction) onNewGame();
    else onOpenFolder();
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) onBack();
    else if (key === EMenuKey.Left) focusOn(focus - 1);
    else if (key === EMenuKey.Right) focusOn(focus + 1);
    else if (key === EMenuKey.Confirm) press(focus);
  });

  return (
    <EmptyState
      box={layout.content}
      title="No Quest Logs Found"
      body="There are no save files yet. Start a new game to create one"
    >
      <box className="emptySavesActions" style={{ marginTop: layout.emptyGap }}>
        <ButtonRow
          buttons={actions}
          buttonWidth={layout.emptyButtonWidth}
          height={layout.buttonHeight}
          gap={px(28)}
          font={layout.buttonFont}
          focus={focus}
          onFocus={focusOn}
          onPress={press}
        />
      </box>
    </EmptyState>
  );
}
