import { EArrowDirection } from "@/types/buttons";
import { EFormFactor } from "@/types/engine";
import { ESettingKind } from "@/types/settings";
import type { CrNodeHandle } from "creact";
import type { TSettingValue, TValueItem } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import { formatSetting } from "@/utils/settings/formatSetting";
import { rowGeometry } from "@/utils/settings/rowGeometry";
import { stepSetting } from "@/utils/settings/stepSetting";
import { SettingPill } from "./SettingPill";
import { SettingSlider } from "./SettingSlider";
import "./settingRow.css";

export interface ISettingRowProps {
  item: TValueItem;
  value: TSettingValue | undefined;
  width: number;
  height: number;
  font: number;
  selected: boolean;
  followed: boolean;
  view: CrNodeHandle | null;
  onHover: () => void;
  onChange: (value: TSettingValue) => void;
  onDrag?: (dragging: boolean) => void;
  anchorRef?: (handle: CrNodeHandle | null) => void;
}

export function SettingRow({ item, value, width, height, font, selected, followed, view, onHover, onChange, onDrag, anchorRef }: ISettingRowProps) {
  const ui = useUiScale();
  const { px } = ui;
  const scrollRef = useScrollIntoView(followed, view);
  const geometry = rowGeometry(width, height, ui);
  const lampSize = Math.max(4, Math.round(geometry.controlHeight * 0.26));
  const selectOnPress = ui.formFactor === EFormFactor.Phone ? onHover : undefined;

  const attach = (handle: CrNodeHandle | null): void => {
    scrollRef(handle);
    anchorRef?.(handle);
  };

  const opens = item.kind === ESettingKind.Controls;

  const step = (delta: number): void => {
    const next = stepSetting(item, value, delta);
    if (next !== undefined && next !== value) onChange(next);
  };

  const arrowButton = (direction: EArrowDirection, delta: number) => (
    <box
      className="settingRowArrow"
      style={{ width: geometry.arrowHitWidth, height: geometry.arrowHitHeight }}
      onClick={selected && !opens ? () => step(delta) : undefined}
    >
      {selected && !opens && <ArrowButton direction={direction} size={geometry.arrowSize} onPress={() => step(delta)} />}
    </box>
  );

  return (
    <box className="settingRow" style={{ width, height }} onPointerEnter={onHover} onPointerDown={selectOnPress} ref={attach}>
      {selected && <box className="settingRowGlow" style={{ width, height, borderRadius: px(6) }} />}
      {selected && <box className="settingRowLine" style={{ top: height - 1, width }} />}
      <box className="settingRowLabelBox" style={{ width: geometry.labelWidth, paddingLeft: geometry.padLeft }}>
        <text className={selected ? "settingRowLabel settingRowLabelOn" : "settingRowLabel"} style={{ fontSize: font }}>
          {item.label}
        </text>
      </box>
      <box className="settingRowControl" style={{ marginRight: geometry.rightPad }}>
        <box className="settingRowArrowSlot" style={{ marginRight: geometry.arrowGap }}>
          {arrowButton(EArrowDirection.Left, -1)}
        </box>
        {item.kind === ESettingKind.Slider ? (
          <SettingSlider
            item={item}
            value={typeof value === "number" ? value : item.min}
            width={geometry.controlWidth}
            height={geometry.controlHitHeight}
            rowHeight={height}
            font={font}
            selected={selected}
            onChange={onChange}
            onDrag={onDrag}
          />
        ) : (
          <box className="settingRowPillHit" style={{ width: geometry.controlWidth, height: geometry.controlHitHeight }} onClick={() => (opens ? onChange("") : step(1))}>
            <SettingPill width={geometry.controlWidth} height={geometry.controlHeight} lit={selected}>
              {item.kind === ESettingKind.Toggle && (
                <box
                  className={value === true ? "settingPillLamp settingPillLampOn" : "settingPillLamp"}
                  style={{ width: lampSize, height: lampSize, borderRadius: lampSize, marginRight: px(10) }}
                />
              )}
              <text className={selected ? "settingPillText settingPillTextOn" : "settingPillText"} style={{ fontSize: Math.round(font * 0.92) }}>
                {formatSetting(item, value)}
              </text>
            </SettingPill>
          </box>
        )}
        <box className="settingRowArrowSlot" style={{ marginLeft: geometry.arrowGap }}>
          {arrowButton(EArrowDirection.Right, 1)}
        </box>
      </box>
    </box>
  );
}
