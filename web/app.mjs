// Liga o terminal da pagina (xterm.js + xterm-pty) ao Bere compilado em WebAssembly.
import { Terminal } from "./vendor/xterm.mjs";            // xterm.js 6.0.0 (MIT)
import { openpty } from "./vendor/xterm-pty.mjs";         // xterm-pty 0.13.0 (MIT)
import iniciarBere from "./bere.mjs";

const xterm = new Terminal({ cols: 80, rows: 30, cursorBlink: true,
  fontFamily: 'ui-monospace, Consolas, "Cascadia Mono", monospace', fontSize: 14,
  theme: { background: "#000000" } });
xterm.open(document.getElementById("terminal"));
const { master, slave } = openpty();
xterm.loadAddon(master);
xterm.focus();

const bere = await iniciarBere({ pty: slave });

document.getElementById("baixar").addEventListener("click", () => {
  let texto;
  try { texto = bere.FS.readFile("dados/livro.csv", { encoding: "utf8" }); }
  catch { alert("O livro-caixa ainda não existe: entre no sistema primeiro."); return; }
  const link = document.createElement("a");
  link.href = URL.createObjectURL(new Blob([texto], { type: "text/csv" }));
  link.download = "livro.csv";
  link.click();
  URL.revokeObjectURL(link.href);
});
