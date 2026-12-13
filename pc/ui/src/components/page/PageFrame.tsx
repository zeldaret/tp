import type { ReactNode } from "react";
import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { pressMenuKey, useUiScale } from "@/hooks";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { pageFrameLayout } from "./pageFrameLayout";
import { PageHint } from "./PageHint";
import { PageLegend } from "./PageLegend";
import "./pageFrame.css";

export interface IPageFrameProps {
  title: string;
  hint?: string;
  legend: readonly TLegendEntry[];
  onBack?: () => void;
  children: ReactNode;
}

export function PageFrame({ title, hint, legend, onBack, children }: IPageFrameProps) {
  const ui = useUiScale();
  const frame = pageFrameLayout(ui);
  const back = ui.formFactor === EFormFactor.Phone ? (onBack ?? (() => pressMenuKey(EMenuKey.Back))) : undefined;

  return (
    <box className="pageFrame">
      <box key={title} className="pageFrameTitle">
        <TitlePlate box={frame.titlePlate} title={title} onBack={back} />
      </box>
      <PageLegend entries={legend} />
      <box className="pageFrame pageFrameContent">{children}</box>
      {hint && <PageHint text={hint} />}
    </box>
  );
}
