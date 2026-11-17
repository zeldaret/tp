import { useState } from "react";
import { EModsPacksTab } from "@/types/modsPacks";
import type { TModsPacksTabProps } from "@/types/modsPacks";
import { ERoute } from "@/types/router";
import { useUiSound } from "@/hooks";
import { useMenuMusic } from "@/hooks/mainMenu";
import { MenuLayout } from "@/layouts/menu/MenuLayout";
import { OverlayLayout } from "@/layouts/overlay/OverlayLayout";
import { useRouter } from "@/router/routerContext";
import { ModsTab } from "@/parts/mods/ModsTab";
import { modsPacksTabs } from "@/parts/modsPacks/modsPacksTabs";
import { PacksTab } from "@/parts/texturePacks/PacksTab";
import { ThemesTab } from "@/parts/themes/ThemesTab";

export function ModsPacks() {
  const router = useRouter();
  const sound = useUiSound();
  const [tab, setTab] = useState(EModsPacksTab.Mods);
  const fromPause = router.from === ERoute.Pause;

  useMenuMusic(false, !fromPause);

  const selectTab = (next: EModsPacksTab): void => {
    if (next === tab) return;

    sound.hover();
    setTab(next);
  };

  const tabProps: TModsPacksTabProps = {
    tab,
    onSelectTab: selectTab,
    onSwitchTab: (delta) => selectTab((tab + delta + modsPacksTabs.length) % modsPacksTabs.length),
    onExit: () => {
      sound.click();
      router.replace(fromPause ? ERoute.Pause : ERoute.MainMenu);
    },
  };

  const body = (
    <>
      {tab === EModsPacksTab.Mods && <ModsTab {...tabProps} />}
      {tab === EModsPacksTab.TexturePacks && <PacksTab {...tabProps} />}
      {tab === EModsPacksTab.Themes && <ThemesTab {...tabProps} />}
    </>
  );

  if (fromPause) return <OverlayLayout>{body}</OverlayLayout>;

  return <MenuLayout intro={false}>{body}</MenuLayout>;
}
