import type { ReactNode } from "react";
import type { TLegendEntry } from "@/types/input";
import type { EModsPacksTab } from "@/types/modsPacks";
import { useUiScale } from "@/hooks";
import { PageFrame } from "@/components/page/PageFrame";
import { TabBar } from "@/components/tabs/TabBar";
import { modsPacksLayout } from "./modsPacksLayout";
import { modsPacksTabs } from "./modsPacksTabs";

export interface IModsPacksFrameProps {
  tab: EModsPacksTab;
  legend: readonly TLegendEntry[];
  onSelectTab: (tab: EModsPacksTab) => void;
  onBack: () => void;
  children: ReactNode;
}

export function ModsPacksFrame({ tab, legend, onSelectTab, onBack, children }: IModsPacksFrameProps) {
  const layout = modsPacksLayout(useUiScale());

  return (
    <PageFrame title="Mods & Packs" legend={legend} onBack={onBack}>
      <TabBar box={layout.tabs} font={layout.tabFont} labels={modsPacksTabs} selectedIndex={tab} focused={false} onSelect={onSelectTab} />
      {children}
    </PageFrame>
  );
}
