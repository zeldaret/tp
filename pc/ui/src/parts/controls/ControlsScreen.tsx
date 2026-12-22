import { useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TControlsItem, TRebindItem, TSettingValues } from "@/types/settings";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { useRebind } from "@/hooks/settings/useRebind";
import { useControllerName } from "@/hooks/input/useControllerName";
import { pageContent } from "@/engine/boxes";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { frameLabelColor } from "@/utils/buttons/frameLabelColor";
import { bottomRow, canvas, chip, columns, gamepadArt, keyboardArt } from "./controlsLayout";
import { GamepadDiagram } from "./GamepadDiagram";
import { KeyboardDiagram } from "./KeyboardDiagram";
import "./controls.css";

const entrance = ["controlsFromLeft", "controlsFromRight", "controlsFromBelow"];
const entranceDelayMS = 80;
const staggerMS = 30;

export interface IControlsScreenProps {
  controls: TControlsItem;
  values: TSettingValues;
  onClose: () => void;
}

export function ControlsScreen({ controls, values, onClose }: IControlsScreenProps) {
  const ui = useUiScale();
  const sound = useUiSound();
  const rebind = useRebind();
  const controllerName = useControllerName();
  const [column, setColumn] = useState(0);
  const [row, setRow] = useState(0);

  const box = pageContent(ui);
  const body = panelBody(ui, box, false);
  const scale = Math.min(body.width / canvas.width, body.height / canvas.height);
  const groups = columns.map((actions) =>
    actions.map((action) => controls.items.find((item) => item.action === action)).filter((item): item is TRebindItem => item !== undefined),
  );
  const focused = groups[column]?.[row];
  const binding = (item: TRebindItem): string => String(values[item.id] ?? "");

  const focusOn = (nextColumn: number, nextRow: number): void => {
    const count = groups[nextColumn]?.length ?? 0;
    if (count === 0) return;

    const clamped = Math.max(0, Math.min(nextRow, count - 1));
    if (nextColumn === column && clamped === row) return;

    sound.hover();
    setColumn(nextColumn);
    setRow(clamped);
  };

  const press = (item: TRebindItem): void => {
    if (rebind.waitingId) return;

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

  const sideKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) focusOn(column, row - 1);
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
      if (key === EMenuKey.Back) close();
      else if (key === EMenuKey.Confirm) {
        if (focused) press(focused);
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
            <GamepadDiagram width={gamepadArt.width * scale} action={focused?.action ?? -1} />
          ) : (
            <KeyboardDiagram scale={scale} selected={focused ? binding(focused) : ""} bound={groups.flat().map(binding)} />
          )}
        </box>
        {controls.source === "gamepad" && (
          <box className="controlsName" style={{ top: bottomRow.top * scale, width: bottomRow.width * scale, height: chip.height * scale }}>
            <text className="controlsChipName" style={{ fontSize: 22 * scale }}>
              {controllerName}
            </text>
          </box>
        )}
        {groups.map((group, columnIndex) =>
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
