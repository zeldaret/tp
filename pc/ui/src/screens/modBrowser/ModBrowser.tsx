import { useEffect, useState } from "react";
import type { CrElement } from "@getcreact/creact";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { EBrowseView, EBrowseZone, ECatalogModStatus, EInstallPhase, ELinkKind, ELoad, EPagerItem, ESearchItem, EToolbarItem } from "@/types/modBrowser";
import type { TCatalogInstalled, TCatalogMod, TCatalogRow, TFilterOption } from "@/types/modBrowser";
import { ERoute } from "@/types/router";
import { useMenuKeys, useToast, useUiScale, useUiSound } from "@/hooks";
import { useMenuMusic } from "@/hooks/mainMenu";
import { useBrowseFilters } from "@/hooks/modBrowser/useBrowseFilters";
import { useBrowseFocus } from "@/hooks/modBrowser/useBrowseFocus";
import { useModBrowser } from "@/hooks/modBrowser/useModBrowser";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { PageFrame } from "@/components/page/PageFrame";
import { EmptyState } from "@/components/panels/EmptyState";
import { Toast } from "@/components/panels/Toast";
import { BrowseGrid } from "@/parts/modBrowser/BrowseGrid";
import { LinkInstall } from "@/parts/modBrowser/LinkInstall";
import { ModDetail } from "@/parts/modBrowser/ModDetail";
import { ModSidebar } from "@/parts/modBrowser/ModSidebar";
import { modBrowserLayout } from "@/parts/modBrowser/modBrowserLayout";
import { scrollViewBy } from "@/utils/lists/scrollViewBy";
import { wrapIndex } from "@/utils/math/wrapIndex";
import { catalogModStatus } from "@/utils/modBrowser/catalogModStatus";
import { detailMessage } from "@/utils/modBrowser/detailMessage";
import { installAction } from "@/utils/modBrowser/installAction";
import { installedEntry } from "@/utils/modBrowser/installedEntry";
import { linkKey } from "@/utils/modBrowser/linkKey";

const noMods: TCatalogMod[] = [];
const noInstalls: TCatalogInstalled[] = [];
const prefetchDelayMS = 250;

const gridLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Prev, label: "Prev Page" },
  { key: EMenuKey.Next, label: "Next Page" },
  { key: EMenuKey.Back, label: "Back" },
];

const pickerLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Toggle" },
  { key: EMenuKey.Back, label: "Done" },
];

const linkLegend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Install" },
  { key: EMenuKey.Back, label: "Cancel" },
];

function browseLegend(view: EBrowseView, modView: readonly TLegendEntry[], pickerOpen: boolean): readonly TLegendEntry[] {
  if (view === EBrowseView.Link) return linkLegend;
  if (view === EBrowseView.Mod) return modView;

  return pickerOpen ? pickerLegend : gridLegend;
}

function modLegend(installLabel: string | undefined, canUninstall: boolean): readonly TLegendEntry[] {
  const legend: TLegendEntry[] = [];
  if (installLabel) legend.push({ key: EMenuKey.Confirm, label: installLabel });
  if (canUninstall) legend.push({ key: EMenuKey.Extra, label: "Uninstall" });
  legend.push({ key: EMenuKey.Back, label: "Back" });

  return legend;
}

export function ModBrowser() {
  const router = useRouter();
  const ui = useUiScale();
  const layout = modBrowserLayout(ui);
  const sound = useUiSound();
  const inGame = router.inGame;
  const [toast, showToast] = useToast();
  const { state, actions } = useModBrowser(showToast);
  const filters = useBrowseFilters(state, actions, layout.columns * layout.rows);
  const [view, setView] = useState(EBrowseView.Grid);
  const [codeText, setCodeText] = useState("");
  const [editing, setEditing] = useState<ESearchItem | null>(null);
  const [pickerIndex, setPickerIndex] = useState<number | null>(null);
  const [galleryIndex, setGalleryIndex] = useState(0);
  const [detailView, setDetailView] = useState<CrElement | null>(null);

  useMenuMusic(false, !inGame);

  const installs = state?.installs ?? noInstalls;
  const install = state?.install;
  const installingSlug = install?.phase === EInstallPhase.Downloading ? install.target : "";
  const rows: TCatalogRow[] = (state?.listing.mods ?? noMods).map((mod) => ({ mod, status: catalogModStatus(mod, installs, installingSlug) }));
  const categoryTotal = (state?.categories ?? []).reduce((sum, category) => sum + category.modCount, 0);
  const categories: TFilterOption[] = [{ slug: "", name: "All", modCount: categoryTotal }, ...(state?.categories ?? [])];
  const labelCount = state?.labels.length ?? 0;

  const detailReady = state?.detail.load === ELoad.Ready;
  const detail = state && state.detail.load !== ELoad.Failed ? state.detail.mod : null;
  const detailStatus = detail ? catalogModStatus(detail, installs, installingSlug) : ECatalogModStatus.Available;
  const detailInstalled = detail ? installedEntry(detail, installs) : undefined;
  const detailInstallLabel = detail && detailReady && install ? installAction(detail, detailStatus, install) : undefined;
  const canUninstall = Boolean(detailInstalled && !detailInstalled.manual && installingSlug === "");
  const link = state?.link ?? null;

  useEffect(() => {
    if (!link) return;
    if (link.kind === ELinkKind.Archive) {
      setView(EBrowseView.Link);
      return;
    }
    setGalleryIndex(0);
    setView(EBrowseView.Mod);
    actions.dismissLink();
  }, [linkKey(link)]);

  const exit = (): void => {
    sound.click();
    router.replace(ERoute.Mods);
  };

  const openRow = (index: number): void => {
    const row = rows[index];
    if (!row) return;

    sound.click();
    actions.open(row.mod.slug);
    setGalleryIndex(0);
    setView(EBrowseView.Mod);
  };

  const backToGrid = (): void => {
    sound.click();
    if (view === EBrowseView.Link) actions.dismissLink();
    setView(EBrowseView.Grid);
  };

  const plateBack = (): void => {
    if (view !== EBrowseView.Grid) backToGrid();
    else if (pickerIndex !== null) setPickerIndex(null);
    else exit();
  };

  const submit = (item: ESearchItem): void => {
    if (item === ESearchItem.Search) filters.search.submit();
    else if (codeText.trim()) {
      actions.enter(codeText.trim());
      setCodeText("");
    }
  };

  const pressToolbar = (item: EToolbarItem): void => {
    if (item === EToolbarItem.Sort) filters.sort.cycle();
    else if (item === EToolbarItem.Official) filters.official.toggle();
    else if (labelCount > 0) {
      sound.click();
      setPickerIndex(0);
    }
  };

  const press = (zone: EBrowseZone, index: number): void => {
    if (zone === EBrowseZone.Search) setEditing(index === ESearchItem.Code ? ESearchItem.Code : ESearchItem.Search);
    else if (zone === EBrowseZone.Categories) filters.category.select(categories[index]?.slug ?? "");
    else if (zone === EBrowseZone.Toolbar) pressToolbar(index);
    else if (zone === EBrowseZone.Grid) openRow(index);
    else filters.turnPage(index === EPagerItem.Previous ? -1 : 1);
  };

  const focus = useBrowseFocus({ categories: categories.length, cards: rows.length, columns: layout.columns }, { press, turnPage: filters.turnPage });
  const focusedSlug = view === EBrowseView.Grid && focus.zone === EBrowseZone.Grid ? (rows[focus.indexOf(EBrowseZone.Grid)]?.mod.slug ?? "") : "";

  useEffect(() => {
    if (!focusedSlug) return;

    const timer = setTimeout(() => actions.prefetch(focusedSlug), prefetchDelayMS);

    return () => clearTimeout(timer);
  }, [focusedSlug]);

  const installDetail = (): void => {
    if (detailInstallLabel) actions.install();
  };

  const uninstallDetail = (): void => {
    if (canUninstall && detailInstalled) actions.uninstall(detailInstalled.id);
  };

  const pickerKey = (key: EMenuKey, index: number): void => {
    if (key === EMenuKey.Back) setPickerIndex(null);
    else if (key === EMenuKey.Left || key === EMenuKey.Up) setPickerIndex(wrapIndex(index - 1, labelCount));
    else if (key === EMenuKey.Right || key === EMenuKey.Down) setPickerIndex(wrapIndex(index + 1, labelCount));
    else if (key === EMenuKey.Confirm) {
      const label = state?.labels[index];
      if (label) filters.labels.toggle(label.slug);
    }
  };

  const gridKey = (key: EMenuKey): void => {
    if (pickerIndex !== null) pickerKey(key, pickerIndex);
    else if (key === EMenuKey.Back && focus.zone === EBrowseZone.Grid) exit();
    else focus.handleKey(key);
  };

  const modKey = (key: EMenuKey): void => {
    if (key === EMenuKey.Back) backToGrid();
    else if (key === EMenuKey.Confirm) installDetail();
    else if (key === EMenuKey.Extra) uninstallDetail();
    else if (key === EMenuKey.Left && detail) setGalleryIndex(wrapIndex(galleryIndex - 1, detail.gallery.length));
    else if (key === EMenuKey.Right && detail) setGalleryIndex(wrapIndex(galleryIndex + 1, detail.gallery.length));
    else if (key === EMenuKey.Up) scrollViewBy(detailView, -ui.px(160));
    else if (key === EMenuKey.Down) scrollViewBy(detailView, ui.px(160));
  };

  useMenuKeys(true, (key) => {
    if (view === EBrowseView.Grid) gridKey(key);
    else if (view === EBrowseView.Mod) modKey(key);
    else if (key === EMenuKey.Back) backToGrid();
    else if (key === EMenuKey.Confirm) actions.installLink();
  });

  const legend = browseLegend(view, modLegend(detailInstallLabel, canUninstall), pickerIndex !== null);
  const loading = detailMessage(state?.detail);

  const body = (
    <PageFrame title="Browse Mods" legend={legend} onBack={plateBack}>
      {view === EBrowseView.Grid && (
        <BrowseGrid
          layout={layout}
          state={state}
          filters={filters}
          categories={categories}
          rows={rows}
          focus={focus}
          editing={editing}
          codeText={codeText}
          pickerIndex={pickerIndex}
          onCodeText={setCodeText}
          onSubmit={submit}
          onEditEnd={() => setEditing(null)}
          onPickerHover={setPickerIndex}
          onPress={press}
        />
      )}
      {view === EBrowseView.Mod && detail && install && (
        <>
          <ModDetail
            box={layout.modMain}
            mod={detail}
            status={detailStatus}
            font={layout.font}
            titleFont={layout.titleFont}
            galleryIndex={galleryIndex}
            view={detailView}
            onView={setDetailView}
            onGallery={setGalleryIndex}
          />
          <ModSidebar
            box={layout.modSide}
            mod={detail}
            status={detailStatus}
            installed={detailInstalled}
            install={install}
            ready={detailReady}
            gameVersion={state?.gameVersion ?? ""}
            font={layout.font}
            buttonHeight={layout.buttonHeight}
            uninstallHeight={layout.uninstallHeight}
            showQr={layout.showQr}
            qrSize={layout.qrSize}
            onInstall={installDetail}
            onUninstall={uninstallDetail}
          />
        </>
      )}
      {view === EBrowseView.Mod && !detail && <EmptyState box={layout.modMain} title={loading.title} body={loading.body} />}
      {view === EBrowseView.Link && link && install && <LinkInstall box={layout.modMain} link={link} install={install} onInstall={actions.installLink} onCancel={backToGrid} />}
      <Toast toast={toast} />
    </PageFrame>
  );

  if (inGame) return <OverlayLayout>{body}</OverlayLayout>;

  return <MenuLayout intro={false}>{body}</MenuLayout>;
}
