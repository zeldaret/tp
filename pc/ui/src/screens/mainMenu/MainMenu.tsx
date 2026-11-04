import { ESound } from "@/types/bridge";
import { EMenuKey } from "@/types/input";
import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuContext, TMenuEntry, TMenuFocus } from "@/types/mainMenu";
import { ERoute } from "@/types/router";
import { useMenuKeys, useReadyAfter, useUiScale } from "@/hooks";
import { useRouter } from "@/router/routerContext";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { MenuContext, useLatestSave, useMenuActions, useMenuFocus, useMenuMusic, useMoreMenu } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { MenuColumn, MenuHint, MenuLegend, MenuSecondary } from "@/parts/mainMenu";
import { morePanelItems } from "@/parts/mainMenu/panels/MorePanel";
import { mainItems } from "@/utils/mainMenu/mainItems";
import "./mainMenu.css";

const inputDelayMS = 1500;
const returnInputDelayMS = 150;

export function MainMenu() {
  const { leaving, from } = useRouter();
  const { px } = useUiScale();
  const { loading: saveLoading, save } = useLatestSave();
  const items = mainItems(saveLoading || save !== null);
  const fromSaves = from === ERoute.Saves;

  const ready = useReadyAfter(fromSaves ? returnInputDelayMS : inputDelayMS);
  const nav = useMenuFocus(items, fromSaves ? EMenuItem.Load : undefined);
  const more = useMoreMenu(items, nav.setFocus);
  const actions = useMenuActions(more.open);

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
      <MenuLayout intro={!fromSaves}>
        <box className={leaving ? "mainMenu mainMenuLeaving" : "mainMenu"} onClick={clickAway}>
          <TitlePlate box={{ left: px(96), top: px(62), width: px(400), height: px(66) }} title="Courage Reborn" crest entering />
          <MenuLegend />
          <MenuColumn />
          <MenuSecondary />
          <MenuHint />
        </box>
      </MenuLayout>
    </MenuContext.Provider>
  );
}
