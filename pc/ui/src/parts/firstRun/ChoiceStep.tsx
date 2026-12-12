import type { ReactNode } from "react";
import type { TChoiceCard, TFirstRunLayout } from "@/types/firstRun";
import { ChoiceCard } from "./ChoiceCard";
import { ChoiceColumns } from "./ChoiceColumns";
import "./choiceStep.css";

export interface IChoiceStepProps<TValue> {
  layout: TFirstRunLayout;
  subtitle: string;
  cards: readonly TChoiceCard<TValue>[];
  focus: number;
  chosen: TValue | null;
  onFocusCard: (index: number) => void;
  onChooseCard: (index: number) => void;
  children: ReactNode;
}

export function ChoiceStep<TValue>({ layout, subtitle, cards, focus, chosen, onFocusCard, onChooseCard, children }: IChoiceStepProps<TValue>) {
  const cardNodes = cards.map((card, index) => (
    <box key={card.title} className="choiceStepCard" style={{ marginLeft: index === 0 ? 0 : layout.cardGap }}>
      <ChoiceCard
        width={layout.cardWidth}
        height={layout.cardHeight}
        icon={card.icon}
        title={card.title}
        description={card.description}
        focused={focus === index}
        chosen={chosen === card.value}
        onHover={() => onFocusCard(index)}
        onPress={() => onChooseCard(index)}
      />
    </box>
  ));

  if (layout.columns) {
    return (
      <ChoiceColumns columns={layout.columns} subtitle={subtitle} subtitleFont={layout.subtitleFont} cards={cardNodes}>
        {children}
      </ChoiceColumns>
    );
  }

  return (
    <box className="choiceStep">
      <text className="choiceStepSubtitle" style={{ fontSize: layout.subtitleFont, marginBottom: layout.subtitleGap }}>
        {subtitle}
      </text>
      <box className="choiceStepCards">{cardNodes}</box>
      {children}
    </box>
  );
}
