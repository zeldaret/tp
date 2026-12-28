import { EFormFactor } from "@/types/engine";

export function isMobileSystem(formFactor: EFormFactor, system: string): boolean {
  return formFactor === EFormFactor.Phone || /android/i.test(system);
}
