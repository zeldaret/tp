import { useState } from "react";
import { EMenuKey } from "@/types/input";
import { ESavesTool, ESavesZone } from "@/types/saves";
import type { TSaveFile, TSavesLayout } from "@/types/saves";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { FileBar } from "./FileBar";
import { FileRail } from "./FileRail";
import { SaveSlotCard } from "./SaveSlotCard";
import { logsLabel } from "@/utils/saves/logsLabel";
import { fileTools } from "./fileTools";
import "./slotsView.css";

export interface ISlotsViewProps {
  layout: TSavesLayout;
  file: TSaveFile;
  fileIndex: number;
  fileCount: number;
  slotIndex: number;
  onFocusSlot: (index: number) => void;
  onOpenSlot: (index: number) => void;
  onSwitchFile: (delta: number) => void;
  onOpenPicker: () => void;
  onTool: (tool: ESavesTool) => void;
  onBack: () => void;
}

export function SlotsView({
  layout,
  file,
  fileIndex,
  fileCount,
  slotIndex,
  onFocusSlot,
  onOpenSlot,
  onSwitchFile,
  onOpenPicker,
  onTool,
  onBack,
}: ISlotsViewProps) {
  const { px } = useUiScale();
  const sound = useUiSound();
  const [zone, setZone] = useState(ESavesZone.Slots);
  const [tool, setTool] = useState(ESavesTool.OpenFolder);
  const lastSlot = file.slots.length - 1;
  const toolGap = layout.toolGap;
  const toolWidth = Math.min(px(330), Math.round((layout.footer.width - toolGap * 2) / fileTools.length));

  const focusFile = (): void => {
    if (zone === ESavesZone.File) return;

    sound.hover();
    setZone(ESavesZone.File);
  };

  const focusSlot = (index: number): void => {
    if (zone === ESavesZone.Slots && index === slotIndex) return;

    sound.hover();
    setZone(ESavesZone.Slots);
    onFocusSlot(index);
  };

  const focusTool = (next: ESavesTool): void => {
    if (zone === ESavesZone.Tools && next === tool) return;

    sound.hover();
    setZone(ESavesZone.Tools);
    setTool(next);
  };

  const fileKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left) onSwitchFile(-1);
    else if (key === EMenuKey.Right) onSwitchFile(1);
    else if (key === EMenuKey.Down) focusSlot(0);
    else if (key === EMenuKey.Confirm) onOpenPicker();
  };

  const slotKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up) {
      if (slotIndex === 0) focusFile();
      else focusSlot(slotIndex - 1);
    } else if (key === EMenuKey.Down) {
      if (slotIndex < lastSlot) focusSlot(slotIndex + 1);
      else focusTool(tool);
    } else if (key === EMenuKey.Confirm) onOpenSlot(slotIndex);
  };

  const toolKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Left) focusTool(Math.max(ESavesTool.OpenFolder, tool - 1));
    else if (key === EMenuKey.Right) focusTool(Math.min(ESavesTool.DeleteFile, tool + 1));
    else if (key === EMenuKey.Up) focusSlot(lastSlot);
    else if (key === EMenuKey.Confirm) onTool(tool);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) onBack();
    else if (key === EMenuKey.Prev) onSwitchFile(-1);
    else if (key === EMenuKey.Next) onSwitchFile(1);
    else if (key === EMenuKey.Extra) onOpenPicker();
    else if (zone === ESavesZone.File) fileKey(key);
    else if (zone === ESavesZone.Tools) toolKey(key);
    else slotKey(key);
  });

  return (
    <>
      {!layout.rail && (
        <FileBar
          box={layout.fileBar}
          font={layout.barFont}
          label={file.filename}
          detail={logsLabel(file)}
          index={fileIndex}
          total={fileCount}
          focused={zone === ESavesZone.File}
          onPrev={() => onSwitchFile(-1)}
          onNext={() => onSwitchFile(1)}
          onOpen={onOpenPicker}
          onHover={focusFile}
        />
      )}
      {file.slots.map((slot, i) => {
        const box = layout.slots[i];
        if (!box) return null;

        return (
          <box key={`${file.id}-${i}`} className="slotsViewSlot" style={{ left: box.left, top: box.top }}>
            <SaveSlotCard
              width={box.width}
              height={box.height}
              slot={slot}
              selected={zone === ESavesZone.Slots && slotIndex === i}
              delay={i * 60}
              onHover={() => focusSlot(i)}
              onPress={() => onOpenSlot(i)}
            />
          </box>
        );
      })}
      {!layout.rail && (
        <ButtonRow
          box={layout.footer}
          buttons={fileTools}
          buttonWidth={toolWidth}
          height={layout.footer.height}
          gap={toolGap}
          font={layout.buttonFont}
          focus={zone === ESavesZone.Tools ? tool : null}
          onFocus={focusTool}
          onPress={onTool}
        />
      )}
      {layout.rail && (
        <FileRail
          rail={layout.rail}
          font={layout.barFont}
          buttonHeight={layout.buttonHeight}
          buttonFont={layout.buttonFont}
          gap={toolGap}
          label={file.filename}
          detail={logsLabel(file)}
          index={fileIndex}
          total={fileCount}
          focused={zone === ESavesZone.File}
          tool={zone === ESavesZone.Tools ? tool : null}
          onPrev={() => onSwitchFile(-1)}
          onNext={() => onSwitchFile(1)}
          onOpen={onOpenPicker}
          onHover={focusFile}
          onFocusTool={focusTool}
          onTool={onTool}
        />
      )}
    </>
  );
}
