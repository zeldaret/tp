export enum EChoiceIcon {
  Wolf = "wolf",
  Triforce = "triforce",
  Chest = "chest",
  Hourglass = "hourglass",
}

export enum EPlayStyle {
  Courage = "cr",
  Vanilla = "vanilla",
}

export enum EModsChoice {
  Yes = "yes",
  No = "no",
}

export enum EFirstRunStep {
  PlayStyle = "playStyle",
  Mods = "mods",
}

export type TChoiceCard<TValue> = {
  value: TValue;
  title: string;
  description: string;
  icon: EChoiceIcon;
};

export type TFirstRunLayout = {
  subtitleFont: number;
  subtitleGap: number;
  cardWidth: number;
  cardHeight: number;
  cardGap: number;
  rowGap: number;
  checkWidth: number;
  checkHeight: number;
  buttonGap: number;
  buttonWidth: number;
  buttonHeight: number;
  buttonFont: number;
};
