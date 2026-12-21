const pluginId = "dev.kevo.sok-language";

function createSokMode(StreamLanguage) {
  const keywords = new Set(["tulis","tetep","robah","mun","lain","salila","keur","dina","fungsi","paké","balikeun","jeung","atawa","teu"]);
  const constants = new Set(["leres","salah","kosong"]);
  const builtins = new Set(["panjang","asupkeun","konci","nilai","jinis","kana_angka","mutlak","rapihkeun","aya"]);
  return StreamLanguage.define({
    startState: () => ({}),
    token(stream) {
      if (stream.eatSpace()) return null;
      if (stream.peek() === "#") { stream.skipToEnd(); return "comment"; }
      const quote = stream.peek();
      if (quote === '"' || quote === "'") {
        stream.next();
        let escaped = false;
        while (!stream.eol()) {
          const ch = stream.next();
          if (escaped) escaped = false;
          else if (ch === "\\\\") escaped = true;
          else if (ch === quote) break;
        }
        return "string";
      }
      if (stream.match(/^[0-9]+(?:\\.[0-9]+)?/)) return "number";
      if (stream.match(/^(?:==|!=|<=|>=|[+*/%<>=!-])/)) return "operator";
      if (stream.match(/^[{}()[\\],:]/)) return "punctuation";
      if (stream.match(/^[\\p{L}_][\\p{L}\\p{N}_]*/u)) {
        const word = stream.current();
        if (keywords.has(word)) return "keyword";
        if (constants.has(word)) return "atom";
        if (builtins.has(word)) return "builtin";
        return "variableName";
      }
      stream.next();
      return null;
    }
  });
}

if (typeof window !== "undefined" && window.acode) {
  const editorLanguages = acode.require("editorLanguages");
  const cm = acode.require("codemirror");
  const mode = createSokMode(cm.language.StreamLanguage);
  acode.setPluginInit(pluginId, async () => {
    editorLanguages.register("sok", ["sok"], "SOK", async () => mode, {
      aliases: ["Sunda Objektif Kreatif"],
      filenameMatchers: [/\\.sok$/i]
    });
  });
  acode.setPluginUnmount(pluginId, () => editorLanguages.unregister("sok"));
}
