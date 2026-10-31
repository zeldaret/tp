import { ESound, ETrack } from "@/types/bridge";
import { EMenuKey } from "@/types/input";
import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuContext, TMenuEntry, TMenuFocus } from "@/types/mainMenu";
import { useDelayedTrack, useMenuKeys, useReadyAfter, useUiScale } from "@/hooks";
import { useRouter } from "@/router/routerContext";
import { Backdrop } from "@/components/backgrounds/Backdrop";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { MenuContext, useLatestSave, useMenuActions, useMenuFocus, useMoreMenu } from "@/hooks/mainMenu";
import { MenuDividers, MenuColumn, MenuHint, MenuLegend, MenuSecondary } from "@/parts/mainMenu";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";
import "./mainMenu.css";

const inputDelayMS = 1500;
const musicDelayMS = 5000;
const musicBackFadeDelayMS = 600;

function mainItems(hasSave: boolean): TMenuEntry[] {
  const start: TMenuEntry[] = hasSave
    ? [
        { key: EMenuItem.Continue, label: "Continue", hint: "Resume your most recent save" },
        { key: EMenuItem.Load, label: "Load Game", hint: "Pick a hero and load an existing save" },
      ]
    : [{ key: EMenuItem.New, label: "New Game", hint: "Choose a slot and begin a fresh save" }];

  return [
    ...start,
    { key: EMenuItem.Mods, label: "Mods", hint: "Manage mods" },
    { key: EMenuItem.TexturePacks, label: "Texture Packs", hint: "Manage texture packs" },
    { key: EMenuItem.Settings, label: "Settings", hint: "Display, audio, controls" },
    { key: EMenuItem.More, label: "More", hint: "Show additional options" },
  ];
}

export function MainMenu() {
  const { leaving } = useRouter();
  const { screen, px } = useUiScale();
  const { loading: saveLoading, save } = useLatestSave();
  const items = mainItems(saveLoading || save !== null);

  const ready = useReadyAfter(inputDelayMS);
  const nav = useMenuFocus(items);
  const more = useMoreMenu(items, nav.setFocus);
  const actions = useMenuActions(more.open);

  useDelayedTrack(ETrack.Menu, musicDelayMS, !leaving, musicBackFadeDelayMS);

  useMenuKeys(ready && !leaving, (key) => {
    if (key === EMenuKey.Back) {
      if (more.isOpen) more.close(ESound.Click);
      else actions.back();
      return;
    }

    if (key === EMenuKey.Confirm) {
      if (nav.entry) actions.activate(nav.entry);
      return;
    }

    if (more.isOpen && key === EMenuKey.Left) {
      more.close(ESound.Hover);
      return;
    }

    nav.move(key);
  });

  const hover = (next: TMenuFocus): void => {
    if (more.isOpen && next.zone !== EMenuZone.More) return;

    nav.focusOn(next);
  };

  const click = (entry: TMenuEntry): void => {
    if (more.isOpen && !morePanelItems.includes(entry)) return;

    actions.activate(entry);
  };

  const clickAway = (): void => {
    if (more.isOpen) more.close(ESound.Click);
  };

  const menu: TMenuContext = {
    save,
    saveLoading,
    items,
    entry: nav.entry,
    moreOpen: more.isOpen,
    pressed: actions.pressed,
    isFocused: nav.isFocused,
    hover,
    activate: click,
    closeMore: more.close,
  };

  return (
    <MenuContext.Provider value={menu}>
      <box className="mainMenu" onClick={clickAway}>
        <Backdrop screen={screen} />
        <MenuDividers />
        <box className={leaving ? "mainMenuLayer mainMenuLeaving" : "mainMenuLayer"}>
          <TitlePlate
            box={{ left: px(96), top: px(62), width: px(400), height: px(66) }}
            title="Courage Reborn"
            crest
            entering
          />
          <MenuLegend />
          <MenuColumn />
          <MenuSecondary />
          <MenuHint />
        </box>
      </box>
    </MenuContext.Provider>
  );
}
