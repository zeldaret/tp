import { useState } from "react";
import { ESound } from "@/types/bridge";
import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import { EMenuZone } from "@/types/mainMenu";
import type { TMenuContext, TMenuEntry, TMenuFocus } from "@/types/mainMenu";
import { useMenuKeys, useReadyAfter, useUiScale } from "@/hooks";
import { useRouter } from "@/router/routerContext";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { MenuContext, useLatestSave, useMenuActions, useMenuFocus, useMenuMusic, useMenuPreferences, useMoreMenu, useNewGame } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { MenuColumn, MenuHint, MenuLegend, MenuSecondary } from "@/parts/mainMenu";
import { PhoneMenu } from "@/parts/mainMenu/layout/PhoneMenu";
import { pageFrameLayout } from "@/components/page/pageFrameLayout";
import { NewGameEntry } from "@/parts/nameEntry/NewGameEntry";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";
import { mainItems } from "@/utils/mainMenu/mainItems";
import { returnItem } from "@/utils/mainMenu/returnItem";
import "./mainMenu.css";

const inputDelayMS = 1500;
const returnInputDelayMS = 150;

export function MainMenu() {
  const { leaving, from } = useRouter();
  const ui = useUiScale();
  const frame = pageFrameLayout(ui);
  const { loading: saveLoading, save } = useLatestSave();
  const items = mainItems(saveLoading || save !== null);
  const returnTo = returnItem(from);
  const [intro] = useState(!returnTo);

  const ready = useReadyAfter(returnTo ? returnInputDelayMS : inputDelayMS);
  const nav = useMenuFocus(items, returnTo);
  const more = useMoreMenu(items, nav.setFocus, nav.focus.zone === EMenuZone.More);
  const preferences = useMenuPreferences();
  const newGame = useNewGame();
  const actions = useMenuActions(more.open, preferences, newGame.begin);

  useMenuMusic(leaving);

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
    intro,
    save,
    saveLoading,
    items,
    entry: nav.entry,
    moreOpen: more.isOpen,
    preferences,
    pressed: actions.pressed,
    isFocused: nav.isFocused,
    hover,
    activate: click,
    closeMore: more.close,
  };

  return (
    <MenuContext.Provider value={menu}>
      <MenuLayout intro={intro} screenshots={preferences.screenshotsShown}>
        <box className={leaving ? "mainMenu mainMenuLeaving" : "mainMenu"} onClick={clickAway}>
          <TitlePlate box={frame.titlePlate} title="Courage Reborn" crest entering={intro} />
          <MenuLegend />
          {ui.formFactor === EFormFactor.Phone ? <PhoneMenu /> : <MenuColumn />}
          <MenuSecondary />
          <MenuHint />
        </box>
        <NewGameEntry newGame={newGame} />
      </MenuLayout>
    </MenuContext.Provider>
  );
}
