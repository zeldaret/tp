import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { ESetupStep } from "@/types/setup";
import type { ESetupAction, TSetupLayout, TSetupState } from "@/types/setup";
import { useMenuKeys, useUiSound } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { setupButtons } from "@/utils/setup/setupButtons";
import { setupFocus } from "@/utils/setup/setupFocus";
import { setupProgress } from "@/utils/setup/setupProgress";
import { setupSubtitle } from "@/utils/setup/setupSubtitle";
import { SetupPathField } from "./SetupPathField";
import { SetupProgress } from "./SetupProgress";
import "./setupPanel.css";

export interface ISetupPanelProps {
  layout: TSetupLayout;
  setup: TSetupState;
  locked: boolean;
  onAction: (action: ESetupAction) => void;
}

export function SetupPanel({ layout, setup, locked, onAction }: ISetupPanelProps) {
  const sound = useUiSound();
  const buttons = setupButtons(setup);
  const focusKey = `${setup.step}:${setup.path}`;
  const [focus, setFocus] = useState({ key: focusKey, index: setupFocus(buttons) });
  const index = focus.key === focusKey ? focus.index : setupFocus(buttons);

  const focusOn = (next: number): void => {
    if (next === index || buttons[next]?.disabled) return;

    sound.hover();
    setFocus({ key: focusKey, index: next });
  };

  const move = (delta: number): void => {
    for (let next = index + delta; next >= 0 && next < buttons.length; next += delta) {
      if (!buttons[next]?.disabled) {
        focusOn(next);
        return;
      }
    }
  };

  const press = (at: number): void => {
    const button = buttons[at];
    if (!button || button.disabled || locked) return;

    sound.click();
    onAction(button.action);
  };

  useMenuKeys(buttons.length > 0 && !locked, (key) => {
    if (key === EMenuKey.Left || key === EMenuKey.Prev) move(-1);
    else if (key === EMenuKey.Right || key === EMenuKey.Next) move(1);
    else if (key === EMenuKey.Confirm) press(index);
  });

  const width = layout.columnWidth;
  const failed = setup.step === ESetupStep.Error;
  const picking = setup.step === ESetupStep.Pick || failed;
  const subtitleFont = layout.subtitleFont;

  return (
    <box className="setupPanel" style={{ width }}>
      <text
        key={`${setup.step}${setup.error ?? ""}`}
        className={failed ? "setupPanelSubtitle setupPanelSubtitleFailed" : "setupPanelSubtitle"}
        style={{ fontSize: subtitleFont, width, lineHeight: `${Math.round(subtitleFont * 1.45)}px` }}
      >
        {setupSubtitle(setup)}
      </text>
      <box className="setupPanelBody" style={{ width, height: layout.bodyHeight, marginTop: layout.bodyGap }}>
        {picking ? <SetupPathField width={width} path={setup.path} failed={failed} /> : <SetupProgress width={width} progress={setupProgress(setup)} />}
      </box>
      <box className="setupPanelActions" style={{ height: layout.buttonHeight, marginTop: layout.actionsGap }}>
        {buttons.length > 0 && (
          <ButtonRow
            buttons={buttons}
            buttonWidth={layout.buttonWidth}
            height={layout.buttonHeight}
            gap={layout.buttonGap}
            font={layout.buttonFont}
            focus={index}
            onFocus={focusOn}
            onPress={press}
          />
        )}
      </box>
    </box>
  );
}
