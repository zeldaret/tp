import type { ComponentType } from "react";
import { EArrowDirection } from "@/types/buttons";
import type { IArrowIconProps } from "@/types/buttons";
import { ArrowDown } from "./ArrowDown";
import { ArrowLeft } from "./ArrowLeft";
import { ArrowRight } from "./ArrowRight";
import { ArrowUp } from "./ArrowUp";
import "./arrowButton.css";

const arrowIcons: Readonly<Record<EArrowDirection, ComponentType<IArrowIconProps>>> = {
  [EArrowDirection.Left]: ArrowLeft,
  [EArrowDirection.Right]: ArrowRight,
  [EArrowDirection.Up]: ArrowUp,
  [EArrowDirection.Down]: ArrowDown,
};

const nudgeClasses: Readonly<Partial<Record<EArrowDirection, string>>> = {
  [EArrowDirection.Left]: "arrowButton arrowButtonNudgeLeft",
  [EArrowDirection.Right]: "arrowButton arrowButtonNudgeRight",
};

export interface IArrowButtonProps {
  direction: EArrowDirection;
  size: number;
  dim?: boolean;
  onPress?: () => void;
}

export function ArrowButton({ direction, size, dim = false, onPress }: IArrowButtonProps) {
  const className = dim ? "arrowButton" : (nudgeClasses[direction] ?? "arrowButton");
  const Icon = arrowIcons[direction];

  return (
    <box
      className={className}
      style={{ width: size, height: size, opacity: dim ? 0.3 : 1 }}
      onClick={(event) => {
        event.stopPropagation();
        onPress?.();
      }}
    >
      <Icon size={size} />
    </box>
  );
}
