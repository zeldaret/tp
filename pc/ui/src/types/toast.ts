export enum EToastTone {
  Info = "info",
  Success = "success",
  Warn = "warn",
}

export type TToast = {
  message: string | null;
  tone: EToastTone;
  nonce: number;
};

export type TShowToast = (message: string, tone?: EToastTone) => void;
