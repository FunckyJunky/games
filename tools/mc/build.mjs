// node tools/mc/build.mjs: puts flow.js into page.html -> public/other/mc/index.html
import fs from "fs";
const d = new URL("./", import.meta.url), r = (f) => fs.readFileSync(new URL(f, d), "utf8");
fs.writeFileSync(new URL("../../public/other/mc/index.html", d), r("page.html").replace("/*FLOW*/", () => r("flow.js")));
