import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { EThemesHeadAction, EThemesZone } from "@/types/themes";
import { EToastTone } from "@/types/toast";
import { useMenuKeys, useToast, useUiScale, useUiSound } from "@/hooks";
import { useThemes } from "@/hooks/themes/useThemes";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { List } from "@/components/lists/List";
import { ListRow } from "@/components/lists/ListRow";
import { Panel } from "@/components/panels/Panel";
import { Toast } from "@/components/panels/Toast";
import { DetailsPopup } from "@/parts/modsPacks/DetailsPopup";
import { ModsPacksFrame } from "@/parts/modsPacks/ModsPacksFrame";
import { modsPacksLayout } from "@/parts/modsPacks/modsPacksLayout";
import { clamp } from "@/utils/math/clamp";
import { ThemeDetail } from "./ThemeDetail";
import { ThemePreview } from "./ThemePreview";
import { ThemeRow } from "./ThemeRow";
import { themesLayout } from "./themesLayout";
import "./themesTab.css";

const headButtons: readonly TRowButton[] = [{ label: "Reload Themes" }, { label: "Open Themes Folder" }];

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Use" },
  { key: EMenuKey.Back, label: "Back" },
];

export function ThemesTab({ tab, active, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const frame = modsPacksLayout(ui);
  const layout = themesLayout(ui, frame);
  const phone = ui.formFactor === EFormFactor.Phone;
  const sound = useUiSound();
  const { themes, select, reload, openFolder } = useThemes();
  const [toast, showToast] = useToast();
  const [zone, setZone] = useState<EThemesZone>(EThemesZone.List);
  const [headButton, setHeadButton] = useState(0);
  const [chosenRow, setChosenRow] = useState(0);
  const [detailsOpen, setDetailsOpen] = useState(false);
  const list = themes ?? [];
  const row = clamp(chosenRow, 0, Math.max(0, list.length - 1));
  const focused = list[row];

  const focusZone = (nextZone: EThemesZone, buttonIndex?: number): void => {
    setZone(nextZone);
    if (buttonIndex !== undefined) setHeadButton(buttonIndex);
  };

  const focusRow = (index: number): void => {
    setZone(EThemesZone.List);
    if (index === row) return;

    sound.hover();
    setChosenRow(index);
  };

  const runHeadAction = (action: number): void => {
    sound.click();
    if (action === EThemesHeadAction.Reload) {
      reload();
      showToast("Themes reloaded", EToastTone.Success);
    } else {
      openFolder();
      showToast("Opened the themes folder");
    }
  };

  const use = (index: number): void => {
    const theme = list[index];
    if (!theme || theme.active) return;

    sound.click();
    setChosenRow(index);
    select(theme.id);
  };

  const openDetails = (index: number): void => {
    sound.click();
    focusRow(index);
    setDetailsOpen(true);
  };

  useMenuKeys(active, (key) => {
    if (key === EMenuKey.Prev) onSwitchTab(-1);
    else if (key === EMenuKey.Next) onSwitchTab(1);
    else if (key === EMenuKey.Back) {
      if (zone === EThemesZone.Head) setZone(EThemesZone.List);
      else onExit();
    } else if (zone === EThemesZone.Head) {
      if (key === EMenuKey.Left && headButton > 0) setHeadButton(headButton - 1);
      else if (key === EMenuKey.Right && headButton < headButtons.length - 1) setHeadButton(headButton + 1);
      else if (key === EMenuKey.Down) setZone(EThemesZone.List);
      else if (key === EMenuKey.Confirm) runHeadAction(headButton);
    } else {
      if (key === EMenuKey.Up) {
        if (row === 0) setZone(EThemesZone.Head);
        else focusRow(row - 1);
      } else if (key === EMenuKey.Down && row < list.length - 1) {
        focusRow(row + 1);
      } else if (key === EMenuKey.Confirm) {
        use(row);
      }
    }
  });

  const count = list.length;
  const activeCount = list.filter((t) => t.active).length;

  return (
    <box style={{ display: active ? undefined : "none" }}>
      <ModsPacksFrame tab={tab} legend={legend} onSelectTab={onSelectTab} onBack={onExit}>
        {layout.showSummary && (
          <box className="themesHeadSummary" style={{ left: layout.summary.left, top: layout.summary.top, width: layout.summary.width, height: layout.summary.height }}>
            <box className="themesHeadDot" style={{ width: Math.max(4, ui.px(7)), height: Math.max(4, ui.px(7)), marginRight: ui.px(12) }} />
            <text className="themesHeadText" style={{ fontSize: ui.px(18) }}>
              {`${count} INSTALLED`}
            </text>
            <text className="themesHeadDim" style={{ fontSize: ui.px(18), marginLeft: ui.px(16) }}>
              {`${activeCount} ACTIVE`}
            </text>
          </box>
        )}
        <ButtonRow
          box={layout.headActions}
          buttons={headButtons}
          buttonWidth={layout.headButtonWidth}
          height={layout.headActions.height}
          gap={layout.buttonGap}
          font={layout.buttonFont}
          focus={zone === EThemesZone.Head ? headButton : null}
          onFocus={(next) => focusZone(EThemesZone.Head, next)}
          onPress={runHeadAction}
        />
        <Panel box={layout.list}>
          <List box={layout.listBody} gap={layout.rowGap}>
            {(rowWidth, view) =>
              list.map((theme, index) =>
                phone ? (
                  <ThemeRow
                    key={theme.id}
                    theme={theme}
                    width={rowWidth}
                    height={layout.rowHeight}
                    font={layout.rowFont}
                    detailsWidth={layout.detailsWidth}
                    selected={zone === EThemesZone.List && index === row}
                    view={view}
                    onHover={() => focusRow(index)}
                    onPress={() => use(index)}
                    onDetails={() => openDetails(index)}
                  />
                ) : (
                  <ListRow
                    key={theme.id}
                    width={rowWidth}
                    height={layout.rowHeight}
                    font={layout.rowFont}
                    label={theme.name}
                    sub={`${theme.author} · ${theme.version}`}
                    detail={theme.active ? "ACTIVE" : undefined}
                    selected={zone === EThemesZone.List && index === row}
                    view={view}
                    onHover={() => focusRow(index)}
                    onPress={() => use(index)}
                  />
                ),
              )
            }
          </List>
        </Panel>
        {focused?.previewUrl && !phone && <ThemePreview box={layout.preview} theme={focused} />}
        {focused && !phone && <ThemeDetail box={layout.detail} theme={focused} />}
        {phone && detailsOpen && focused && (
          <DetailsPopup
            layout={frame.popup}
            buttons={[{ label: focused.active ? "Active" : "Use Theme", disabled: focused.active }]}
            onPress={() => use(row)}
            onClose={() => setDetailsOpen(false)}
          >
            {focused.previewUrl && <ThemePreview box={layout.popupPreview} theme={focused} />}
            <ThemeDetail box={focused.previewUrl ? layout.popupDetail : frame.popup.body} theme={focused} showHints={false} />
          </DetailsPopup>
        )}
        <Toast toast={toast} />
      </ModsPacksFrame>
    </box>
  );
}
