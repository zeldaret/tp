export type TSaveSlot = {
  index: number;
  empty: boolean;
  name: string | null;
  horseName: string | null;
  location: string | null;
  hours: number;
  rupees: number;
  hearts: number;
  lastPlayedISO: string | null;
};

export type TSaveFile = {
  id: string;
  filename: string;
  slots: TSaveSlot[];
};

export type TLatestSave = {
  loading: boolean;
  save: TSaveSlot | null;
};
