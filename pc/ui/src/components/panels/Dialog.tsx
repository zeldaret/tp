import { useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { centerBox } from "@/engine/boxes";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { PanelFrame } from "./PanelFrame";
import "./dialog.css";

export interface IDialogProps {
  title: string;
  body: string;
  confirmLabel: string;
  cancelLabel?: string;
  danger?: boolean;
  onConfirm: () => void;
  onCancel: () => void;
}

export function Dialog({ title, body, confirmLabel, cancelLabel = "Cancel", danger = false, onConfirm, onCancel }: IDialogProps) {
  const { screen, px } = useUiScale();
  const sound = useUiSound();
  const [focus, setFocus] = useState(1);

  const focusOn = (index: number): void => {
    if (index === focus) return;

    sound.hover();
    setFocus(index);
  };

  const press = (index: number): void => {
    sound.click();
    if (index === 0) onConfirm();
    else onCancel();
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

  const box = centerBox({ left: 0, top: 0, width: screen.width, height: screen.height }, px(780), px(360));
  const pad = px(40);
  const bodyFont = px(22);

  return (
    <box className="dialogShade" style={{ width: screen.width, height: screen.height }} onClick={(event) => event.stopPropagation()}>
      <box className="dialogCard" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
        <PanelFrame width={box.width} height={box.height} />
        <box className="dialogBody" style={{ width: box.width, height: box.height, paddingTop: pad, paddingBottom: pad, paddingLeft: pad, paddingRight: pad }}>
          <text className={danger ? "dialogTitle dialogTitleDanger" : "dialogTitle"} style={{ fontSize: px(30) }}>
            {title}
          </text>
          <box className="dialogRule" style={{ width: Math.round(box.width * 0.6), marginTop: px(12), marginBottom: px(18) }} />
          <text className="dialogText" style={{ fontSize: bodyFont, width: box.width - pad * 2, lineHeight: `${Math.round(bodyFont * 1.4)}px` }}>
            {body}
          </text>
          <ButtonRow
            buttons={[{ label: confirmLabel, danger }, { label: cancelLabel }]}
            buttonWidth={px(270)}
            height={px(58)}
            gap={px(36)}
            font={px(22)}
            focus={focus}
            onFocus={focusOn}
            onPress={press}
          />
        </box>
      </box>
    </box>
  );
}
