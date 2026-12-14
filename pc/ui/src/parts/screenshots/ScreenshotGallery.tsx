import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
import { EDispatchType, ESystemTarget } from "@/types/bridge";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EScreenshotsZone } from "@/types/screenshots";
import type { TScreenshot } from "@/types/screenshots";
import { EToastTone } from "@/types/toast";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useMenuKeys, useScreenshots, useToast, useUiScale, useUiSound } from "@/hooks";
import { confirmBackLegend } from "@/components/buttons/prompts";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { PageFrame } from "@/components/page/PageFrame";
import { Dialog } from "@/components/panels/Dialog";
import { Toast } from "@/components/panels/Toast";
import { clamp } from "@/utils/math/clamp";
import { galleryHint } from "@/utils/screenshots/galleryHint";
import { moveGridFocus } from "@/utils/screenshots/moveGridFocus";
import { screenshotDate } from "@/utils/screenshots/screenshotDate";
import { viewerLegend } from "@/utils/screenshots/viewerLegend";
import { EmptyScreenshots } from "./EmptyScreenshots";
import { GalleryPager } from "./GalleryPager";
import { ScreenshotGrid } from "./ScreenshotGrid";
import { ScreenshotViewer } from "./ScreenshotViewer";
import { screenshotsLayout } from "./screenshotsLayout";

const tools: readonly TRowButton[] = [{ label: "Open Folder" }];

const gridLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "View" },
  { key: EMenuKey.Extra, label: "Delete" },
  { key: EMenuKey.Back, label: "Back" },
];

export interface IScreenshotGalleryProps {
  onBack: () => void;
}

export function ScreenshotGallery({ onBack }: IScreenshotGalleryProps) {
  const bridge = useAppBridge();
  const sound = useUiSound();
  const files = useScreenshots();
  const layout = screenshotsLayout(useUiScale());

  const [focus, setFocus] = useState(0);
  const [zone, setZone] = useState(EScreenshotsZone.Grid);
  const [viewing, setViewing] = useState(false);
  const [deleting, setDeleting] = useState<TScreenshot | null>(null);
  const [toast, showToast] = useToast();

  const list = files ?? [];
  const empty = files !== null && list.length === 0;
  const index = clamp(focus, 0, Math.max(0, list.length - 1));
  const focused = list[index];
  const viewed = viewing ? focused : undefined;
  const perPage = layout.cells.length;
  const page = Math.floor(index / perPage);
  const pages = Math.ceil(list.length / perPage);

  const back = (): void => {
    sound.click();
    onBack();
  };

  const focusIndex = (next: number): void => {
    if (zone === EScreenshotsZone.Grid && next === index) return;

    sound.hover();
    setZone(EScreenshotsZone.Grid);
    setFocus(next);
  };

  const focusTools = (): void => {
    if (zone === EScreenshotsZone.Tools) return;

    sound.hover();
    setZone(EScreenshotsZone.Tools);
  };

  const turnPage = (delta: number): void => {
    const next = clamp(page + delta, 0, pages - 1);
    if (next !== page) focusIndex(next * perPage);
  };

  const openViewer = (next: number): void => {
    sound.click();
    setFocus(next);
    setViewing(true);
  };

  const closeViewer = (): void => {
    sound.click();
    setViewing(false);
  };

  const openFolder = (): void => {
    sound.click();
    bridge.dispatch({ type: EDispatchType.SystemOpen, target: ESystemTarget.Screenshots });
    showToast("Opened the screenshots folder");
  };

  const askDelete = (): void => {
    if (!focused) return;

    sound.click();
    setDeleting(focused);
  };

  const toggleInMenu = (): void => {
    if (!focused) return;

    sound.click();
    bridge.dispatch({ type: EDispatchType.ScreenshotMenu, file: focused.file, inMenu: !focused.inMenu });
    showToast(focused.inMenu ? "Hidden from the menu background" : "Shown in the menu background");
  };

  const confirmDelete = (): void => {
    if (!deleting) return;

    bridge.dispatch({ type: EDispatchType.ScreenshotDelete, file: deleting.file });
    showToast("Deleted the screenshot", EToastTone.Warn);
    if (list.length <= 1) setViewing(false);
    setDeleting(null);
  };

  const stepViewer = (delta: number): void => focusIndex(clamp(index + delta, 0, list.length - 1));

  const viewerKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Back) closeViewer();
    else if (key === EMenuKey.Confirm) toggleInMenu();
    else if (key === EMenuKey.Left || key === EMenuKey.Prev) stepViewer(-1);
    else if (key === EMenuKey.Right || key === EMenuKey.Next) stepViewer(1);
    else if (key === EMenuKey.Extra) askDelete();
  };

  const toolsKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Up && focused) focusIndex(index);
    else if (key === EMenuKey.Confirm) openFolder();
  };

  const gridKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Confirm && focused) openViewer(index);
    else if (key === EMenuKey.Extra) askDelete();
    else if (key === EMenuKey.Prev) turnPage(-1);
    else if (key === EMenuKey.Next) turnPage(1);
    else {
      const next = moveGridFocus(index, key, layout.columns, list.length);
      if (key === EMenuKey.Down && next === index) focusTools();
      else focusIndex(next);
    }
  };

  useMenuKeys(!empty, (key) => {
    if (viewed) viewerKey(key);
    else if (key === EMenuKey.Back) back();
    else if (zone === EScreenshotsZone.Tools || !focused) toolsKey(key);
    else gridKey(key);
  });

  const legend = viewed ? viewerLegend(viewed.inMenu) : zone === EScreenshotsZone.Grid && focused ? gridLegend : confirmBackLegend;
  const hint = list.length > 0 && !viewed ? galleryHint(list.length, page, pages) : undefined;

  return (
    <PageFrame title="Screenshots" hint={hint} legend={legend}>
      {empty && <EmptyScreenshots layout={layout} onOpenFolder={openFolder} onBack={back} />}
      {viewed && (
        <ScreenshotViewer
          layout={layout}
          screenshot={viewed}
          position={index + 1}
          total={list.length}
          onClose={closeViewer}
          onToggleInMenu={toggleInMenu}
          onStep={stepViewer}
          onDelete={askDelete}
        />
      )}
      {!viewed && list.length > 0 && (
        <>
          <ScreenshotGrid
            layout={layout}
            screenshots={list}
            firstIndex={page * perPage}
            focus={zone === EScreenshotsZone.Grid ? index : null}
            onHover={focusIndex}
            onPress={openViewer}
          />
          {layout.pager && <GalleryPager pager={layout.pager} page={page} pages={pages} onTurn={turnPage} />}
          <ButtonRow
            box={layout.footer}
            buttons={tools}
            buttonWidth={layout.buttonWidth}
            height={layout.buttonHeight}
            gap={0}
            font={layout.buttonFont}
            focus={zone === EScreenshotsZone.Tools ? 0 : null}
            onFocus={focusTools}
            onPress={openFolder}
          />
        </>
      )}
      <Toast toast={toast} />
      {deleting && (
        <Dialog
          title="Delete Screenshot?"
          body={`The screenshot from ${screenshotDate(deleting)} will be deleted. This cannot be undone.`}
          confirmLabel="Delete"
          danger
          onConfirm={confirmDelete}
          onCancel={() => setDeleting(null)}
        />
      )}
    </PageFrame>
  );
}
