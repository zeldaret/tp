import type { ReactNode } from "react";
import type { TLegendEntry } from "@/types/input";
import { useUiScale } from "@/hooks";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { PageHint } from "./PageHint";
import { PageLegend } from "./PageLegend";
import "./pageFrame.css";

export interface IPageFrameProps {
  title: string;
  hint?: string;
  legend: readonly TLegendEntry[];
  children: ReactNode;
}

export function PageFrame({ title, hint, legend, children }: IPageFrameProps) {
  const { px } = useUiScale();

  return (
    <box className="pageFrame">
      <box key={title} className="pageFrameTitle">
        <TitlePlate box={{ left: px(96), top: px(79), width: px(400), height: px(66) }} title={title} />
      </box>
      <PageLegend entries={legend} />
      <box className="pageFrame pageFrameContent">{children}</box>
      {hint && <PageHint text={hint} />}
    </box>
  );
}
