// Puts together the language servers that come with Bloody Code:
//
//   node tools/servers/build.mjs FOLDER [win32|linux]
//
// FOLDER gets TypeScript's server, which is a program of its own, those for CSS, HTML and JSON as one script each,
// Node.js to run them, and the licenses of all. Everything that is downloaded has its version and its hash here or in
// package-lock.json. Needs Node.js 20 or newer with npm.
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { chmodSync, cpSync, existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { tmpdir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const NODE = '26.15.1';
const TYPESCRIPT = '7.1.2';
const SCHEMAS = 'a9a2443ab237e1dcf07c2df49cbb5c6d3e9e7788';
const github = 'https://raw.githubusercontent.com';
const systems = {
    win32: {
        node: [`https://nodejs.org/dist/v${NODE}/win-x64/node.exe`, 'sha256', 'b1ace379282a421fdd144e7b4b6870bec23daba268f8919e3405b307d7c5500e'],
        typescript: 'sha512-SNVdGaIOq1Ju3DwgbFp6ZgO3mLjR2Glav8VZkTVcfl3yrVVnU5XXKHLHzSNuuQzh/eB72A/+ekqeJ3vr8ofvgQ==',
    },
    linux: {
        node: [`https://nodejs.org/dist/v${NODE}/node-v${NODE}-linux-x64.tar.gz`, 'sha256', '1866b4e5a0116e006cdffd40c32980429760613406df18fa5e8900efd0a662cd'],
        typescript: 'sha512-LSv/JtN5OWFCbptROBUlqgGaYF1f7oF8jDCvrZiGIUQJZZEfCWI6QPVzV3L/o8at0PavPSzrjVhfUPdpJvg0cg==',
    },
};
// The files with help of their own: their schema, what they are called, and the addresses it is known by.
const schemas = [
    ['package', '2e70c0a2b3f4c6ab594f6848e9fc0a2ed8bbda0936dd91a8f98d26df55ea2c9c', ['package.json']],
    ['tsconfig', '2ed1f2f99e1c06d7dab11b289c5f0699a0f521a410a037767e8178d30d0a0acd', ['tsconfig.json', 'tsconfig.*.json', 'tsconfig-*.json']],
    ['jsconfig', '09ed55d85b7d6c31862acddefc96e420771b540dec963cd8beda9e8159b71281', ['jsconfig.json', 'jsconfig.*.json']],
];

const MIT = `The MIT License

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.`;

const here = dirname(fileURLToPath(import.meta.url));
if (!process.argv[2]) throw new Error('Say which folder the servers go to.');
const out = resolve(process.argv[2]);
const name = process.argv[3] ?? process.platform;
const system = systems[name];
if (!system) throw new Error(`There are no servers for ${name}.`);
if (existsSync(out) && readdirSync(out).length > 0) throw new Error(`${out} is not empty.`);
const work = mkdtempSync(join(tmpdir(), 'bloody-code-servers-'));

async function get(url, kind, want, coding = 'hex') {
    const answer = await fetch(url);
    if (!answer.ok) throw new Error(`${url}: ${answer.status}`);
    const bytes = Buffer.from(await answer.arrayBuffer());
    const hash = createHash(kind).update(bytes).digest(coding);
    if (hash !== want) throw new Error(`${url} has the ${kind} ${hash} and not ${want}.`);
    return bytes;
}

/** Unpacks a .tar.gz file into a new folder, without the folder that everything in it is in. */
function unpack(bytes, folder, only = []) {
    const file = `${folder}.tgz`;
    writeFileSync(file, bytes);
    mkdirSync(folder);
    // The one of Windows, because another one in PATH takes C: for the name of a computer.
    const tar = process.platform === 'win32' ? join(process.env.SystemRoot, 'System32', 'tar.exe') : 'tar';
    execFileSync(tar, ['-xzf', file, '-C', folder, '--strip-components=1', ...only]);
}

try {
    mkdirSync(out, { recursive: true });
    const notices = [];
    const notice = (title, from, text) => notices.push(`${'='.repeat(78)}\n${title}\n${from}\n${'='.repeat(78)}\n\n${text.replace(/\r\n/g, '\n').trim()}\n`);

    const program = await get(...system.node);
    if (name === 'win32') writeFileSync(join(out, 'node.exe'), program);
    else {
        unpack(program, join(work, 'node'), [`node-v${NODE}-linux-x64/bin/node`]);
        cpSync(join(work, 'node', 'bin', 'node'), join(out, 'node'));
        chmodSync(join(out, 'node'), 0o755);
    }
    notice(`Node.js ${NODE}`, 'https://nodejs.org', (await get(`${github}/nodejs/node/v${NODE}/LICENSE`, 'sha256', '1566d3e45ef9276ddbf693d9eb7e4fa60d25261c13f9feebb800158294d88cc8')).toString());

    const typescript = join(work, 'typescript');
    unpack(await get(`https://registry.npmjs.org/@typescript/typescript-${name}-x64/-/typescript-${name}-x64-${TYPESCRIPT}.tgz`, 'sha512', system.typescript.slice('sha512-'.length), 'base64'), typescript);
    cpSync(join(typescript, 'lib'), join(out, 'typescript'), { recursive: true });
    if (name !== 'win32') chmodSync(join(out, 'typescript', 'tsc'), 0o755);
    for (const file of ['LICENSE', 'NOTICE.txt']) notice(`TypeScript ${TYPESCRIPT}, ${file}`, 'https://github.com/microsoft/TypeScript', readFileSync(join(typescript, file), 'utf8'));

    for (const file of ['package.json', 'package-lock.json']) cpSync(join(here, file), join(work, file));
    execFileSync('npm', ['ci', '--no-audit', '--no-fund', '--loglevel=error'], { cwd: work, stdio: 'inherit', shell: process.platform === 'win32' });
    const modules = join(work, 'node_modules');
    const servers = join(modules, 'vscode-langservers-extracted');
    const { build, stop } = await import(pathToFileURL(join(modules, 'esbuild', 'lib', 'main.js')));
    const made = await build({
        entryPoints: Object.fromEntries(['css', 'html', 'json'].map((kind) => [kind, join(servers, 'lib', `${kind}-language-server`, 'node', `${kind}ServerMain.js`)])),
        outdir: out,
        bundle: true,
        minify: true,
        platform: 'node',
        target: `node${NODE.split('.')[0]}`,
        // Some packages have a second form that finds its own parts only while it runs.
        mainFields: ['module', 'main'],
        metafile: true,
        logLevel: 'warning',
        absWorkingDir: work,
        plugins: [{
            name: 'types',
            setup(all) {
                // The server for HTML reads what JavaScript knows by itself from a place that is not there anymore.
                all.onLoad({ filter: /html-language-server[\\/]modes[\\/]javascriptLibs\.js$/ }, (args) => {
                    const text = readFileSync(args.path, 'utf8');
                    const contents = text.replace(/var TYPESCRIPT_LIB_SOURCE = .*;/, "var TYPESCRIPT_LIB_SOURCE = (0, path_1.join)(__dirname, 'lib');");
                    if (contents === text) throw new Error('javascriptLibs.js has changed.');
                    return { contents, loader: 'js' };
                });
            },
        }],
    });
    // Its helper would still run, and Windows deletes no program that does.
    await stop();
    // Without this Node looks in the folders above for what kind of scripts these are.
    writeFileSync(join(out, 'package.json'), '{"type":"commonjs"}\n');
    const types = dirname(createRequire(join(servers, 'package.json')).resolve('typescript'));
    mkdirSync(join(out, 'lib'));
    for (const file of readdirSync(types)) if (/^lib\..*\.d\.ts$/.test(file)) cpSync(join(types, file), join(out, 'lib', file));

    // Every package of which something is in the scripts.
    const packages = new Set(Object.keys(made.metafile.inputs).map((file) => file.replaceAll('\\', '/').match(/^(.*node_modules\/(?:@[^/]+\/)?[^/]+)\//)?.[1]).filter(Boolean));
    const told = new Set();
    for (const folder of [...packages].sort()) {
        const about = JSON.parse(readFileSync(join(work, folder, 'package.json'), 'utf8'));
        const title = `${about.name} ${about.version}`;
        if (told.has(title)) continue;
        told.add(title);
        const files = readdirSync(join(work, folder)).filter((file) => /^(licen[cs]e|copying|notice|third.?party)/i.test(file));
        if (files.length === 0) {
            // Microsoft leaves the text out of some packages, and only names the license.
            const author = about.author?.name ?? about.author;
            if (about.license !== 'MIT' || !author) throw new Error(`${title} (${about.license}) has no license text.`);
            notice(title, `https://www.npmjs.com/package/${about.name}`, `Copyright (c) ${author}\n\n${MIT}`);
        }
        for (const file of files) notice(`${title}, ${file}`, `https://www.npmjs.com/package/${about.name}`, readFileSync(join(work, folder, file), 'utf8'));
    }

    const known = [];
    for (const [title, hash, fileMatch] of schemas) {
        const schema = JSON.parse(await get(`${github}/SchemaStore/schemastore/${SCHEMAS}/src/schemas/json/${title}.json`, 'sha256', hash));
        // A file can name its schema itself, and then only that address counts.
        const places = ['https://json.schemastore.org', 'http://json.schemastore.org', 'https://www.schemastore.org', 'https://schemastore.org'].flatMap((site) => [`${site}/${title}`, `${site}/${title}.json`]);
        places.forEach((url, i) => known.push(i === 0 ? { url, fileMatch, schema } : { url, schema: { $ref: places[0] } }));
    }
    writeFileSync(join(out, 'json-settings.json'), JSON.stringify({ json: { validate: { enable: true }, schemas: known } }));
    for (const [file, hash] of [['LICENSE', 'cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30'], ['NOTICE', '8ef971b09c8988fab0872f534432611ba90611ed93da61cb9cf2722c69a570ef']]) notice(`SchemaStore, the schemas in json-settings.json, ${file}`, 'https://github.com/SchemaStore/schemastore', (await get(`${github}/SchemaStore/schemastore/${SCHEMAS}/${file}`, 'sha256', hash)).toString());

    writeFileSync(join(out, 'NOTICES.txt'), `The language servers in this folder are not part of Bloody Code. Each keeps its own license.\n\n${notices.join('\n')}`);
} finally {
    // What went wrong before says more than this.
    try { rmSync(work, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 }); } catch (e) { console.warn(`${work} is still there: ${e.message}`); }
}
