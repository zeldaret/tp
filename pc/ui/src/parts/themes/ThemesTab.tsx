import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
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
import { ModsPacksFrame } from "@/parts/modsPacks/ModsPacksFrame";
import { modsPacksLayout } from "@/parts/modsPacks/modsPacksLayout";
import { clamp } from "@/utils/math/clamp";
import { ThemeDetail } from "./ThemeDetail";
import { themesLayout } from "./themesLayout";
import "./themesTab.css";

const headButtons: readonly TRowButton[] = [{ label: "Reload Themes" }, { label: "Open Themes Folder" }];

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Use" },
  { key: EMenuKey.Back, label: "Back" },
];

export function ThemesTab({ tab, active, onSelectTab, onSwitchTab, onExit }: TModsPacksTabProps) {
  const ui = useUiScale();
  const layout = themesLayout(ui, modsPacksLayout(ui).body);
  const sound = useUiSound();
  const { themes, select, reload, openFolder } = useThemes();
  const [toast, showToast] = useToast();
  const [zone, setZone] = useState<EThemesZone>(EThemesZone.List);
  const [headButton, setHeadButton] = useState(0);
  const [chosenRow, setChosenRow] = useState(0);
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
      <ModsPacksFrame tab={tab} legend={legend} onSelectTab={onSelectTab}>
        <box className="themesHeadSummary" style={{ left: layout.summary.left, top: layout.summary.top, width: layout.summary.width, height: layout.summary.height }}>
          <box className="themesHeadDot" style={{ width: Math.max(4, ui.px(7)), height: Math.max(4, ui.px(7)), marginRight: ui.px(12) }} />
          <text className="themesHeadText" style={{ fontSize: ui.px(18) }}>
            {`${count} INSTALLED`}
          </text>
          <text className="themesHeadDim" style={{ fontSize: ui.px(18), marginLeft: ui.px(16) }}>
            {`${activeCount} ACTIVE`}
          </text>
        </box>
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
              list.map((theme, index) => (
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
              ))
            }
          </List>
        </Panel>
        {focused?.previewUrl && (() => {
          const pw = focused.previewWidth && focused.previewWidth > 0 ? focused.previewWidth : 1;
          const ph = focused.previewHeight && focused.previewHeight > 0 ? focused.previewHeight : 1;
          const pad = ui.px(24);
          const maxW = Math.max(1, layout.preview.width - pad);
          const maxH = Math.max(1, layout.preview.height - pad);
          let imgW = maxW;
          let imgH = imgW * (ph / pw);
          if (imgH > maxH) {
            imgH = maxH;
            imgW = imgH * (pw / ph);
          }
          return (
            <box className="themesTabPreview" style={{ left: layout.preview.left, top: layout.preview.top, width: layout.preview.width, height: layout.preview.height }}>
              <image key={focused.id} className="themesTabPreviewImage" src={focused.previewUrl} style={{ width: imgW, height: imgH }} />
            </box>
          );
        })()}
        {focused && <ThemeDetail box={layout.detail} theme={focused} />}
        <Toast toast={toast} />
      </ModsPacksFrame>
    </box>
  );
}
