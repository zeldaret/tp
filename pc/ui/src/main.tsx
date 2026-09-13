import { createRoot } from "creact";
import "./main.css";

function App() {
  return (
    <box className="overlay">
      <text className="greeting">hello world</text>
    </box>
  );
}

const root = createRoot();
root.render(<App />);
