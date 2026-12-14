import type { ReactNode } from "react";
import type { TFirstRunColumns } from "@/types/firstRun";
import "./choiceColumns.css";

export interface IChoiceColumnsProps {
  columns: TFirstRunColumns;
  subtitle: string;
  subtitleFont: number;
  cards: ReactNode;
  children: ReactNode;
}

export function ChoiceColumns({ columns, subtitle, subtitleFont, cards, children }: IChoiceColumnsProps) {
  const { text, cards: cardsBox } = columns;

  return (
    <box className="choiceColumns">
      <box className="choiceColumnsText" style={{ left: text.left, top: text.top, width: text.width, height: text.height }}>
        <text className="choiceColumnsSubtitle" style={{ fontSize: subtitleFont, width: text.width, lineHeight: `${Math.round(subtitleFont * 1.35)}px` }}>
          {subtitle}
        </text>
        <box className="choiceColumnsControls">{children}</box>
      </box>
      <box className="choiceColumnsCards" style={{ left: cardsBox.left, top: cardsBox.top, width: cardsBox.width, height: cardsBox.height }}>
        {cards}
      </box>
    </box>
  );
}
