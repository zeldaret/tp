import { useState } from "react";
import { EDispatchType, EStartMode, ESystemTarget } from "@/types/bridge";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ERoute } from "@/types/router";
import { ESavesTool, ESavesView } from "@/types/saves";
import type { TSaveFile } from "@/types/saves";
import { EToastTone } from "@/types/toast";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMenuKeys, useSaveFiles, useToast, useUiScale, useUiSound } from "@/hooks";
import { useMenuMusic, useNewGame, useStartGame } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { useRouter } from "@/router/routerContext";
import { confirmBackLegend } from "@/components/buttons/prompts";
import { PageFrame } from "@/components/page/PageFrame";
import { Dialog } from "@/components/panels/Dialog";
import { Toast } from "@/components/panels/Toast";
import { EmptySaves } from "@/parts/saves/EmptySaves";
import { FilePicker } from "@/parts/saves/FilePicker";
import { NameEntry } from "@/parts/nameEntry/NameEntry";
import { LogDetail } from "@/parts/saves/LogDetail";
import { SlotsView } from "@/parts/saves/SlotsView";
import { newestFileIndex } from "@/utils/saves/newestFileIndex";
import { savesLayout } from "@/parts/saves/savesLayout";

const slotsLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Open" },
  { key: EMenuKey.Back, label: "Back" },
  { key: EMenuKey.Extra, label: "Files" },
];

const emptySlotLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "New Game" },
  { key: EMenuKey.Back, label: "Back" },
  { key: EMenuKey.Extra, label: "Files" },
];

export function Saves() {
  const router = useRouter();
  const bridge = useAppBridge();
  const sound = useUiSound();
  const startGame = useStartGame();
  const newGame = useNewGame();
  const files = useSaveFiles();
  const layout = savesLayout(useUiScale());

  const [fileId, setFileId] = useState<string | null>(null);
  const [slotIndex, setSlotIndex] = useState(0);
  const [view, setView] = useState(ESavesView.Slots);
  const [pickerOpen, setPickerOpen] = useState(false);
  const [deleting, setDeleting] = useState<TSaveFile | null>(null);
  const [toast, showToast] = useToast();

  useMenuMusic(false);

  const list = files ?? [];
  const found = list.findIndex((candidate) => candidate.id === fileId);
  const fileIndex = found >= 0 ? found : newestFileIndex(list);
  const file = list[fileIndex];
  const slot = file?.slots[slotIndex];

  const back = (): void => {
    sound.click();
    router.replace(ERoute.MainMenu);
  };

  useMenuKeys(files === null, (key) => {
    if (key === EMenuKey.Back) back();
  });

  const selectFile = (index: number): void => {
    const next = list[index];
    if (!next) return;

    setFileId(next.id);
    setSlotIndex(0);
  };

  const switchFile = (delta: number): void => {
    if (list.length < 2) return;

    sound.hover();
    selectFile((fileIndex + delta + list.length) % list.length);
  };

  const openPicker = (): void => {
    sound.click();
    setPickerOpen(true);
  };

  const openSlot = (index: number): void => {
    const opened = file?.slots[index];
    if (file && opened?.empty) {
      newGame.begin({ mode: EStartMode.Fresh, file: file.id, slot: opened.index });
      return;
    }

    sound.click();
    setSlotIndex(index);
    setView(ESavesView.Log);
  };

  const closeLog = (): void => {
    sound.click();
    setView(ESavesView.Slots);
  };

  const openFolder = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target: ESystemTarget.Saves });
    showToast("Opened the saves folder");
  };

  const runTool = (tool: ESavesTool, target: TSaveFile | undefined = file): void => {
    if (tool === ESavesTool.OpenFolder) {
      openFolder();
    } else if (tool === ESavesTool.NewFile) {
      newGame.begin({ mode: EStartMode.FreshFile });
    } else if (target) {
      sound.click();
      setDeleting(target);
    }
  };

  const confirmDelete = (): void => {
    if (!deleting) return;

    const index = list.findIndex((candidate) => candidate.id === deleting.id);
    const neighbour = list[index + 1] ?? list[index - 1];
    bridge.dispatch({ type: EDispatchType.SaveDelete, file: deleting.id });
    showToast(`Deleted ${deleting.filename}`, EToastTone.Warn);
    setFileId(neighbour?.id ?? null);
    setSlotIndex(0);
    setPickerOpen(false);
    setDeleting(null);
  };

  const inLog = view === ESavesView.Log;
  const title = inLog ? `Quest Log ${slotIndex + 1}` : "Choose a Quest Log";
  const slotsViewLegend = slot?.empty ? emptySlotLegend : slotsLegend;
  const legend = file && !inLog ? slotsViewLegend : confirmBackLegend;

  return (
    <MenuLayout intro={false}>
      <PageFrame title={title} legend={legend}>
      {files && !file && <EmptySaves layout={layout} onNewGame={() => newGame.begin({ mode: EStartMode.Fresh })} onOpenFolder={openFolder} onBack={back} />}
      {file && !inLog && (
        <SlotsView
          layout={layout}
          file={file}
          fileIndex={fileIndex}
          fileCount={list.length}
          slotIndex={slotIndex}
          onFocusSlot={setSlotIndex}
          onOpenSlot={openSlot}
          onSwitchFile={switchFile}
          onOpenPicker={openPicker}
          onTool={runTool}
          onBack={back}
        />
      )}
      {file && slot && inLog && (
        <LogDetail
          layout={layout}
          slot={slot}
          onStart={() => startGame({ mode: EStartMode.Load, file: file.id, slot: slot.index })}
          onBack={closeLog}
        />
      )}
      {pickerOpen && (
        <FilePicker
          layout={layout}
          files={list}
          current={fileIndex}
          onSelect={(index) => {
            selectFile(index);
            setPickerOpen(false);
          }}
          onTool={(tool, index) => runTool(tool, list[index])}
          onClose={() => setPickerOpen(false)}
        />
      )}
      <Toast toast={toast} />
      {newGame.naming && <NameEntry onConfirm={newGame.confirm} onCancel={newGame.cancel} />}
      {deleting && (
        <Dialog
          title="Delete Save File?"
          body={`${deleting.filename} and every quest log inside it will be deleted. This cannot be undone.`}
          confirmLabel="Delete File"
          danger
          onConfirm={confirmDelete}
          onCancel={() => setDeleting(null)}
        />
      )}
      </PageFrame>
    </MenuLayout>
  );
}
