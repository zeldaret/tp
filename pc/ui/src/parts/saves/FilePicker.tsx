import { useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { ESavesTool } from "@/types/saves";
import type { TSaveFile, TSavesLayout } from "@/types/saves";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { takeBottom } from "@/engine/boxes";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { List } from "@/components/lists/List";
import { ListRow } from "@/components/lists/ListRow";
import { Panel } from "@/components/panels/Panel";
import { logsLabel } from "@/utils/saves/logsLabel";
import { panelBody } from "@/utils/panels/panelBody";
import { fileTools } from "./fileTools";
import "./filePicker.css";

export interface IFilePickerProps {
  layout: TSavesLayout;
  files: readonly TSaveFile[];
  current: number;
  onSelect: (index: number) => void;
  onTool: (tool: ESavesTool, index: number) => void;
  onClose: () => void;
}

export function FilePicker({ layout, files, current, onSelect, onTool, onClose }: IFilePickerProps) {
  const ui = useUiScale();
  const { screen, px } = ui;
  const sound = useUiSound();
  const [row, setRow] = useState(current);
  const [tool, setTool] = useState<ESavesTool | null>(null);
  const newFileRow = files.length;

  const focusRow = (index: number): void => {
    if (tool === null && index === row) return;

    sound.hover();
    setTool(null);
    setRow(index);
  };

  const focusTool = (next: ESavesTool): void => {
    if (tool === next) return;

    sound.hover();
    setTool(next);
  };

  const pressRow = (index: number): void => {
    if (index === newFileRow) {
      onTool(ESavesTool.NewFile, index);
      return;
    }

    sound.click();
    onSelect(index);
  };

  const pressTool = (pressed: ESavesTool): void => {
    if (pressed === ESavesTool.DeleteFile && row === newFileRow) return;

    onTool(pressed, row);
  };

  const dismiss = (): void => {
    sound.click();
    onClose();
  };

  useMenuKeys(
    true,
    (key) => {
      if (key === EMenuKey.Back) {
        dismiss();
      } else if (key === EMenuKey.Extra) {
        pressTool(ESavesTool.DeleteFile);
      } else if (tool === null) {
        if (key === EMenuKey.Up) focusRow(Math.max(0, row - 1));
        else if (key === EMenuKey.Down) {
          if (row >= newFileRow) focusTool(ESavesTool.OpenFolder);
          else focusRow(row + 1);
        } else if (key === EMenuKey.Confirm) pressRow(row);
      } else {
        if (key === EMenuKey.Up) focusRow(row);
        else if (key === EMenuKey.Left) focusTool(Math.max(ESavesTool.OpenFolder, tool - 1));
        else if (key === EMenuKey.Right) focusTool(Math.min(ESavesTool.DeleteFile, tool + 1));
        else if (key === EMenuKey.Confirm) pressTool(tool);
      }
    },
    EKeyLayer.Dialog,
  );

  const body = panelBody(ui, layout.picker, true);
  const toolHeight = layout.pickerToolHeight;
  const [listBox, toolBox] = takeBottom({ left: 0, top: 0, width: body.width, height: body.height }, toolHeight, px(14));
  const toolGap = layout.pickerToolGap;
  const { picker } = layout;

  return (
    <box
      className="filePickerShade"
      style={{ width: screen.width, height: screen.height }}
      onClick={(event) => {
        event.stopPropagation();
        dismiss();
      }}
    >
      <box className="filePicker" style={{ width: screen.width, height: screen.height }}>
        <box
          className="filePickerPanel"
          style={{ left: picker.left, top: picker.top, width: picker.width, height: picker.height }}
          onClick={(event) => event.stopPropagation()}
        >
          <Panel box={{ left: 0, top: 0, width: picker.width, height: picker.height }} title="Save Files">
            <List box={listBox} gap={layout.pickerRowGap}>
              {(rowWidth, view) => [
                ...files.map((file, index) => (
                  <ListRow
                    key={file.id}
                    width={rowWidth}
                    height={layout.pickerRowHeight}
                    font={layout.pickerRowFont}
                    label={file.filename}
                    sub={logsLabel(file)}
                    detail={index === current ? "IN VIEW" : undefined}
                    danger={tool === ESavesTool.DeleteFile && index === row}
                    selected={tool === null && index === row}
                    view={view}
                    onHover={() => focusRow(index)}
                    onPress={() => pressRow(index)}
                  />
                )),
                <ListRow
                  key="newFile"
                  width={rowWidth}
                  height={layout.pickerRowHeight}
                  font={layout.pickerRowFont}
                  label="New File"
                  sub="STARTS A NEW GAME IN QUEST LOG 1"
                  selected={tool === null && row === newFileRow}
                  view={view}
                  onHover={() => focusRow(newFileRow)}
                  onPress={() => pressRow(newFileRow)}
                />,
              ]}
            </List>
            <ButtonRow
              box={toolBox}
              buttons={fileTools}
              buttonWidth={Math.round((toolBox.width - toolGap * (fileTools.length - 1)) / fileTools.length)}
              height={toolHeight}
              gap={toolGap}
              font={layout.buttonFont}
              focus={tool}
              onFocus={focusTool}
              onPress={pressTool}
            />
          </Panel>
        </box>
      </box>
    </box>
  );
}
