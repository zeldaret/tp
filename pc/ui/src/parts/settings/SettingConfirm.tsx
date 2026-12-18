import { useEffect, useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { centerBox } from "@/engine/boxes";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { PanelFrame } from "@/components/panels/PanelFrame";
import "./settingConfirm.css";

const confirmMS = 15000;
const tickMS = 1000;

export interface ISettingConfirmProps {
  label: string;
  onKeep: () => void;
  onRevert: () => void;
}

export function SettingConfirm({ label, onKeep, onRevert }: ISettingConfirmProps) {
  const { screen, px } = useUiScale();
  const sound = useUiSound();
  const [focus, setFocus] = useState(0);
  const [secondsLeft, setSecondsLeft] = useState(confirmMS / tickMS);

  useEffect(() => {
    const tick = setTimeout(() => {
      if (secondsLeft > 1) setSecondsLeft(secondsLeft - 1);
      else onRevert();
    }, tickMS);

    return () => clearTimeout(tick);
  }, [secondsLeft]);

  const focusOn = (index: number): void => {
    if (index === focus) return;

    sound.hover();
    setFocus(index);
  };

  const press = (index: number): void => {
    sound.click();
    if (index === 0) onKeep();
    else onRevert();
  };

  useMenuKeys(
    true,
    (key) => {
      if (key === EMenuKey.Left || key === EMenuKey.Prev) focusOn(0);
      else if (key === EMenuKey.Right || key === EMenuKey.Next) focusOn(1);
      else if (key === EMenuKey.Back) press(1);
      else if (key === EMenuKey.Confirm) press(focus);
    },
    EKeyLayer.Dialog,
  );

  const box = centerBox({ left: 0, top: 0, width: screen.width, height: screen.height }, px(520), px(220));
  const pad = px(28);

  return (
    <box className="settingConfirm" style={{ width: screen.width, height: screen.height }} onClick={(event) => event.stopPropagation()}>
      <box className="settingConfirmCard" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
        <PanelFrame width={box.width} height={box.height} />
        <box className="settingConfirmBody" style={{ width: box.width, height: box.height, padding: pad }}>
          <text className="settingConfirmTitle" style={{ fontSize: px(26) }}>
            Keep these settings?
          </text>
          <box className="settingConfirmRule" style={{ width: Math.round(box.width * 0.6), marginTop: px(10), marginBottom: px(12) }} />
          <text className="settingConfirmText" style={{ fontSize: px(19) }}>
            {`${label} reverts in ${secondsLeft}s`}
          </text>
          <ButtonRow
            buttons={[{ label: "Keep" }, { label: "Revert" }]}
            buttonWidth={px(190)}
            height={px(50)}
            gap={px(24)}
            font={px(20)}
            focus={focus}
            onFocus={focusOn}
            onPress={press}
          />
        </box>
      </box>
    </box>
  );
}
