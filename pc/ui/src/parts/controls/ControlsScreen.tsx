import { useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { ESettingKind } from "@/types/settings";
import type { TControlsItem, TRebindItem, TSettingValue, TSettingValues, TSliderItem } from "@/types/settings";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { useRebind } from "@/hooks/settings/useRebind";
import { useControllerName } from "@/hooks/input/useControllerName";
import { useSticks } from "@/hooks/input/useSticks";
import { useStickTest } from "@/hooks/input/useStickTest";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import { SettingSlider } from "@/parts/settings/SettingSlider";
import { stepSetting } from "@/utils/settings/stepSetting";
import { pageContent } from "@/engine/boxes";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { GoldFrameSkin } from "@/components/buttons/GoldFrameSkin";
import { GoldFrameArcs } from "@/components/buttons/GoldFrameArcs";
import { frameLabelColor } from "@/utils/buttons/frameLabelColor";
import { bottomRow, canvas, chip, columns, deadzone, gamepadArt, keyboardArt } from "./controlsLayout";
import { GamepadDiagram } from "./GamepadDiagram";
import { KeyboardDiagram } from "./KeyboardDiagram";
import { DeadzonePreview } from "./DeadzonePreview";
import "./controls.css";

const deadzoneSteps = 2;

const entrance = ["controlsFromLeft", "controlsFromRight", "controlsFromBelow"];
const entranceDelayMS = 80;
const staggerMS = 30;

export interface IControlsScreenProps {
  controls: TControlsItem;
  values: TSettingValues;
  onSet: (id: string, value: TSettingValue) => void;
  onClose: () => void;
}

export function ControlsScreen({ controls, values, onSet, onClose }: IControlsScreenProps) {
  const ui = useUiScale();
  const sound = useUiSound();
  const rebind = useRebind();
  const controllerName = useControllerName();
  const sticks = useSticks(controls.source === "gamepad");
  const { testing, setTesting } = useStickTest();
  const [column, setColumn] = useState(0);
  const [row, setRow] = useState(0);

  const box = pageContent(ui);
  const body = panelBody(ui, box, false);
  const scale = Math.min(body.width / canvas.width, body.height / canvas.height);
  const bindings = columns.map((actions) =>
    actions.map((action) => controls.items.find((item) => item.action === action)).filter((item): item is TRebindItem => item !== undefined),
  );
  const groups = bindings.map((group, index): readonly (TRebindItem | TSliderItem)[] => {
    const slider = controls.deadzones[index];

    return slider ? [...group, slider] : group;
  });
  const focused = groups[column]?.[row];
  const binding = (item: TRebindItem): string => String(values[item.id] ?? "");

  const focusOn = (nextColumn: number, nextRow: number): void => {
    if (testing) return;

    const count = groups[nextColumn]?.length ?? 0;
    if (count === 0) return;

    const clamped = Math.max(0, Math.min(nextRow, count - 1));
    if (nextColumn === column && clamped === row) return;

    sound.hover();
    setColumn(nextColumn);
    setRow(clamped);
  };

  const amount = (item: TSliderItem): number => {
    const value = values[item.id];

    return typeof value === "number" ? value : item.min;
  };

  const step = (item: TSliderItem, delta: number): void => {
    const next = stepSetting(item, amount(item), delta);
    if (next === undefined || next === amount(item)) return;

    sound.click();
    onSet(item.id, next);
  };

  const toggleTest = (): void => {
    sound.click();
    setTesting(!testing);
  };

  const testKey = (item: TSliderItem, key: EMenuKey): void => {
    if (key === EMenuKey.Left) step(item, -deadzoneSteps);
    else if (key === EMenuKey.Right) step(item, deadzoneSteps);
    else if (key === EMenuKey.Confirm || key === EMenuKey.Back) toggleTest();
  };

  const press = (item: TRebindItem): void => {
    if (rebind.waitingId) return;

    if (testing) setTesting(false);

    sound.click();
    rebind.start(item);
  };

  const close = (): void => {
    sound.click();
    onClose();
  };

  const bottomKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left) focusOn(2, row - 1);
    else if (key === EMenuKey.Right) focusOn(2, row + 1);
    else if (key === EMenuKey.Up) {
      const side = row === 0 ? 0 : 1;
      focusOn(side, (groups[side]?.length ?? 1) - 1);
    }
  };

  const entersDeadzone = (key: EMenuKey): boolean => {
    const inward = column === 0 ? EMenuKey.Right : EMenuKey.Left;

    return key === inward && controls.deadzones[column] !== undefined && row === (bindings[column]?.length ?? 0) - 1;
  };

  const sideKey = (key: EMenuKey): void => {
    if (focused?.kind === ESettingKind.Slider && (key === EMenuKey.Left || key === EMenuKey.Right)) {
      const side = key === EMenuKey.Left ? 0 : 1;
      const count = bindings[side]?.length ?? 0;
      focusOn(side, side === column ? count - 1 : count);
    } else if (entersDeadzone(key)) focusOn(column, row + 1);
    else if (key === EMenuKey.Up) focusOn(column, row - 1);
    else if (key === EMenuKey.Left) focusOn(0, row);
    else if (key === EMenuKey.Right) focusOn(1, row);
    else if (key === EMenuKey.Down) {
      if (row + 1 < (groups[column]?.length ?? 0)) focusOn(column, row + 1);
      else focusOn(2, column);
    }
  };

  useMenuKeys(
    true,
    (key) => {
      if (testing && focused?.kind === ESettingKind.Slider) testKey(focused, key);
      else if (key === EMenuKey.Back) close();
      else if (key === EMenuKey.Confirm) {
        if (focused?.kind === ESettingKind.Slider) toggleTest();
        else if (focused) press(focused);
      } else if (column === 2) bottomKey(key);
      else sideKey(key);
    },
    EKeyLayer.Dialog,
  );

  const chipBox = (columnIndex: number, rowIndex: number) => {
    if (columnIndex === 2) return { left: bottomRow.left + rowIndex * (bottomRow.width + bottomRow.gap), top: bottomRow.top, width: bottomRow.width };

    return { left: columnIndex === 0 ? chip.leftX : chip.rightX, top: chip.top + rowIndex * (chip.height + chip.gap), width: chip.width };
  };

  const art = controls.source === "gamepad" ? gamepadArt : keyboardArt;

  return (
    <Panel box={box}>
      <box
        className="controlsCanvas"
        style={{
          left: (body.width - canvas.width * scale) / 2,
          top: (body.height - canvas.height * scale) / 2,
          width: canvas.width * scale,
          height: canvas.height * scale,
        }}
      >
        <box className="controlsSlot controlsDeviceIn" style={{ left: art.left * scale, top: art.top * scale }}>
          {controls.source === "gamepad" ? (
            <GamepadDiagram width={gamepadArt.width * scale} action={focused?.kind === ESettingKind.Rebind ? focused.action : -1} />
          ) : (
            <KeyboardDiagram scale={scale} selected={focused?.kind === ESettingKind.Rebind ? binding(focused) : ""} bound={bindings.flat().map(binding)} />
          )}
        </box>
        {controls.source === "gamepad" && (
          <box className="controlsName" style={{ top: bottomRow.top * scale, width: bottomRow.width * scale, height: chip.height * scale }}>
            <text className="controlsChipName" style={{ fontSize: 22 * scale }}>
              {controllerName}
            </text>
          </box>
        )}
        {controls.deadzones.map((item, index) => {
          const selected = column === index && focused?.id === item.id;
          const textWidth = deadzone.width - deadzone.gate - deadzone.gap - deadzone.pad * 2;

          return (
            <box
              key={item.id}
              className="deadzone"
              style={{
                left: (deadzone.left + index * (deadzone.width + deadzone.gap)) * scale,
                top: deadzone.top * scale,
                width: deadzone.width * scale,
                height: deadzone.height * scale,
                paddingLeft: deadzone.pad * scale,
              }}
              onPointerEnter={() => focusOn(index, bindings[index]?.length ?? 0)}
            >
              {selected && (
                <box className="deadzoneFrame" style={{ width: deadzone.width * scale, height: deadzone.height * scale }}>
                  <GoldFrameSkin width={deadzone.width * scale} height={deadzone.height * scale} scale={ui.scale * 0.7} lit={testing} danger={false} slate={false} />
                  {testing && <GoldFrameArcs scale={ui.scale * 0.7} color="#e8c15a" />}
                </box>
              )}
              <DeadzonePreview
                size={deadzone.gate * scale}
                x={index === 0 ? sticks.lx : sticks.rx}
                y={index === 0 ? sticks.ly : sticks.ry}
                deadzone={amount(item)}
              />
              <box className="deadzoneBody" style={{ marginLeft: deadzone.gap * scale }}>
                <text className="controlsChipName" style={{ fontSize: 20 * scale, color: frameLabelColor(selected, false) }}>
                  {item.label}
                </text>
                <SettingSlider
                  item={{ ...item, preview: true }}
                  value={amount(item)}
                  width={textWidth * scale}
                  height={44 * scale}
                  rowHeight={50 * scale}
                  font={22 * scale}
                  selected={selected}
                  onChange={(value) => onSet(item.id, value)}
                />
                <box className="deadzonePromptSlot" style={{ height: 30 * scale }}>
                  {selected && (
                    <box key={testing ? "done" : "test"} className="deadzonePrompt" onClick={toggleTest}>
                      <PromptGlyph action={EMenuKey.Confirm} size={24 * scale} />
                      <text className="controlsChipName" style={{ fontSize: 17 * scale, marginLeft: 8 * scale }}>
                        {testing ? "Done" : "Test stick"}
                      </text>
                    </box>
                  )}
                </box>
              </box>
            </box>
          );
        })}
        {bindings.map((group, columnIndex) =>
          group.map((item, rowIndex) => {
            const selected = columnIndex === column && rowIndex === row;
            const place = chipBox(columnIndex, rowIndex);

            return (
              <box
                key={item.id}
                className={`controlsChip ${entrance[columnIndex]}`}
                style={{
                  left: place.left * scale,
                  top: place.top * scale,
                  width: place.width * scale,
                  height: chip.height * scale,
                  animationDelay: `${entranceDelayMS + rowIndex * staggerMS}ms`,
                }}
              >
                <GoldSlab
                  width={place.width * scale}
                  height={chip.height * scale}
                  selected={selected}
                  pressed={rebind.waitingId === item.id}
                  delay={0}
                  frameScale={0.7}
                  onHover={() => focusOn(columnIndex, rowIndex)}
                  onPress={() => press(item)}
                >
                  <box className="controlsChipRow" style={{ width: place.width * scale, paddingLeft: 18 * scale, paddingRight: 18 * scale }}>
                    <text className="controlsChipName" style={{ fontSize: 20 * scale, color: frameLabelColor(selected, false) }}>
                      {item.label}
                    </text>
                    <text className="controlsChipValue" style={{ fontSize: 20 * scale }}>
                      {rebind.waitingId === item.id ? "Waiting..." : binding(item)}
                    </text>
                  </box>
                </GoldSlab>
              </box>
            );
          }),
        )}
      </box>
    </Panel>
  );
}
