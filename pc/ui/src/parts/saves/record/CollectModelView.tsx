import type { TCollectModel } from "@/types/saves";
import { useCollectModel } from "@/hooks/saves/useCollectModel";

export interface ICollectModelViewProps {
  model: TCollectModel;
  size: number;
}

export function CollectModelView({ model, size }: ICollectModelViewProps) {
  useCollectModel(model);

  return <image src="native/collect-model" style={{ width: size, height: size }} />;
}
