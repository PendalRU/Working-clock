// Only the new settings are serialized. Existing values (including numeric
// Workshop IDs outside the JavaScript integer range) stay in their source form.
(() => {
  "use strict";
  const record = v => v !== null && typeof v === "object" && !Array.isArray(v);
  const ensure = (ok, message) => { if (!ok) throw new Error(message); };

  // JSON.parse has already validated the grammar. Find the value offsets of
  // direct members only, skipping quoted delimiters and arbitrary subtrees.
  function members(source, start) {
    const fields = new Map();
    const token = /"(?:\\.|[^"\\])*"(\s*:\s*)?|[{}\[\]]/g;
    token.lastIndex = start + 1;
    let m, depth = 0;
    while ((m = token.exec(source))) {
      if (m[0] === "{" || m[0] === "[") depth++;
      else if (m[0] === "}" || m[0] === "]") {
        if (!depth) break;
        depth--;
      } else if (!depth && m[1]) {
        const key = JSON.parse(m[0].slice(0, -m[1].length));
        ensure(!fields.has(key), "Duplicate keys in project.json. Select a clean copy from Wallpaper Editor.");
        fields.set(key, token.lastIndex);
      }
    }
    return fields;
  }

  function formatted(source, body, depth, replaceNull) {
    const nl = source.match(/\r\n|\r|\n/)?.[0];
    if (!nl) {
      const json = JSON.stringify(body);
      return replaceNull ? json : json.slice(1, -1);
    }
    const indent = source.match(/[\r\n]([ \t]+)"/)?.[1]?.slice(0, 10) || "  ";
    const pad = indent.repeat(depth);
    const lines = JSON.stringify(body, null, indent).split("\n");
    const inner = lines.slice(1, -1).map(row => nl + pad + row).join("");
    return replaceNull ? "{" + inner + nl + pad + "}" : inner;
  }

  window.WCMerge = function (bytes, additions) {
    if (bytes instanceof ArrayBuffer) bytes = new Uint8Array(bytes);
    ensure(bytes instanceof Uint8Array && bytes.length && bytes.length <= 2097152,
      "Select a nonempty project.json file up to 2 MB.");
    ensure(record(additions), "Missing control definitions.");
    const bom = bytes[0] === 239 && bytes[1] === 187 && bytes[2] === 191;
    let source, project;
    try {
      source = new TextDecoder("utf-8", {fatal:true}).decode(bytes.subarray(bom ? 3 : 0));
      project = JSON.parse(source);
    } catch {
      throw new Error("Invalid UTF-8 JSON. Choose the project.json saved by Wallpaper Editor.");
    }
    ensure(record(project) && project.type === "web" && project.file === "index.html",
      "Expected a web wallpaper with index.html. Select the imported Working Clock project.json.");
    let at = source.indexOf("{"), depth = 0, replaceNull = false;
    let fields = members(source, at), parent = project;
    const path = ["general", "properties"];
    for (const key of path) {
      if (!fields.has(key)) break;
      at = fields.get(key);
      parent = parent[key];
      depth++;
      if (parent === null) {
        replaceNull = true;
        break;
      }
      ensure(record(parent), "Unexpected " + key + " format in project.json. No changes were made.");
      fields = members(source, at);
    }

    const current = project.general?.properties ?? {};
    let order = 99;
    for (const p of Object.values(current)) {
      if (Number.isSafeInteger(p?.order)) order = Math.max(order, p.order);
    }
    let added = 0;
    const missing = Object.create(null);
    for (const [key, spec] of Object.entries(additions)) {
      ensure(record(spec) && typeof spec.type === "string", "Invalid control definition.");
      if (Object.hasOwn(current, key)) {
        ensure(record(current[key]) && current[key].type === spec.type,
          "Control type conflict for “" + key + "”. Check that you selected the Working Clock project.");
        continue;
      }
      ensure(order < 2147483647, "Existing property order is out of range.");
      missing[key] = {...spec, order: ++order};
      added++;
    }
    if (!added) return {bytes, added};
    let body = missing;
    for (let i = path.length - 1; i >= depth; i--) body = {[path[i]]:body};
    const insert = formatted(source, body, depth, replaceNull);
    let result;
    if (replaceNull) {
      result = source.slice(0, at) + insert + source.slice(at + 4);
    } else {
      // Retain original whitespace after the opening brace, including CRLF.
      const comma = fields.size ? "," : "";
      result = source.slice(0, at + 1) + insert + comma + source.slice(at + 1);
    }
    const check = JSON.parse(result).general.properties;
    ensure(Object.keys(missing).every(k => check[k]?.type === missing[k].type),
      "Unable to verify the merged settings.");
    const output = new TextEncoder().encode((bom ? "\uFEFF" : "") + result);
    ensure(output.length <= 2097152, "The merged project would exceed 2 MB.");
    return {bytes:output, added};
  };
})();
