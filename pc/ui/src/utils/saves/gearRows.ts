import { EGear } from "@/types/saves";
import type { TSaveSlot } from "@/types/saves";

const gearColumns: readonly (readonly EGear[])[][] = [
  [[EGear.OrdonSword, EGear.WoodenSword], [EGear.LightSword, EGear.MasterSword]],
  [[EGear.OrdonShield, EGear.WoodenShield], [EGear.HylianShield]],
  [[EGear.HeroClothes], [EGear.ZoraArmor], [EGear.MagicArmor]],
];

export function gearRows(slot: TSaveSlot): (EGear | null)[][] {
  return gearColumns.map((row) => row.map((options) => options.find((option) => slot.gear.includes(option)) ?? null));
}
