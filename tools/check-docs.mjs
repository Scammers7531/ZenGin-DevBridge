// Checks the documents that lead a user to a release: one stable version in both README files,
// identical code examples in each language pair, working relative links and one plugin version
// in the sources. Historical reports keep their own version numbers.
import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { dirname, join, normalize, relative, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');

function problemsInReadme(name, text) {
    const headline = text.match(/\*\*[^*\n]*?v(\d+\.\d+\.\d+)[^*\n]*\*\*/);
    if (!headline) return { stable: null, problems: [`${name}: no stable version in the headline`] };
    const stable = headline[1];
    const problems = [];
    const expect = (pattern, label) => {
        const found = [...text.matchAll(pattern)];
        if (!found.length) problems.push(`${name}: ${label} is missing`);
        for (const match of found) {
            const wrong = [...match[0].replace(/\]\([^)]*\)/g, ']').matchAll(/(\d+\.\d+\.\d+)/g)].map(m => m[1]).filter(v => v !== stable);
            if (wrong.length) problems.push(`${name}: ${label} names ${wrong[0]}, the stable version is ${stable}`);
        }
    };
    expect(/releases\/download\/v[^)\s]+/g, 'download link');
    expect(/git checkout v[\d.]+\d/g, 'checkout example');
    expect(/\*\*v[\d.]+\d — (?:aktualne wydanie stabilne|current stable release):\*\*.*/g, 'project status');
    return { stable, problems };
}

function codeBlocks(text) {
    return [...text.replace(/\r\n/g, '\n').matchAll(/^[ \t]*```[^\n]*\n([\s\S]*?)^[ \t]*```/gm)].map(match => match[1]);
}

function problemsInPair(name, polish, english) {
    const left = codeBlocks(polish), right = codeBlocks(english);
    if (left.length !== right.length) return [`${name}: ${left.length} code examples in Polish, ${right.length} in English`];
    return left.flatMap((block, index) => block === right[index] ? [] : [`${name}: code example ${index + 1} differs between languages`]);
}

function brokenLinks(name, text, exists) {
    const prose = text.replace(/^[ \t]*```[\s\S]*?^[ \t]*```/gm, '').replace(/`[^`\n]*`/g, '');
    return [...prose.matchAll(/\]\(([^)#\s]+)(?:#[^)\s]*)?\)/g)].map(match => match[1])
        .filter(target => !/^[a-z]+:/i.test(target) && !exists(target))
        .map(target => `${name}: broken link ${target}`);
}

function selfTest() {
    const sound = '**Wydanie v1.2.3**\n[x](https://h/releases/download/v1.2.3/a-1.2.3.zip)\ngit checkout v1.2.3\n**v1.2.3 — aktualne wydanie stabilne:** DLL v1.2.3.';
    const cases = [
        ['a sound README passes', problemsInReadme('r', sound).problems.length === 0],
        ['an old download link is found', problemsInReadme('r', sound.replace('download/v1.2.3', 'download/v1.2.2')).problems.length === 1],
        ['an old checkout is found', problemsInReadme('r', sound.replace('checkout v1.2.3', 'checkout v1.2.2')).problems.length === 1],
        ['an old project status is found', problemsInReadme('r', sound.replace('DLL v1.2.3', 'DLL v1.2.2')).problems.length === 1],
        ['a missing status is found', problemsInReadme('r', sound.replace('aktualne wydanie', 'wydanie')).problems.length === 1],
        ['different examples are found', problemsInPair('p', '```a\n1\n```\n', '```a\n2\n```\n').length === 1],
        ['a missing example is found', problemsInPair('p', '```a\n1\n```\n', '').length === 1],
        ['equal examples pass', problemsInPair('p', '```a\r\n1\r\n```\r\n', '```a\n1\n```\n').length === 0],
        ['a broken link is found', brokenLinks('l', '[a](b.md#c) [d](https://x) `[e](f.md)`', () => false).length === 1]
    ];
    const failed = cases.filter(([, passed]) => !passed);
    if (failed.length) throw new Error(`Self-test failed: ${failed.map(([label]) => label).join('; ')}`);
    console.log(`Self-test: ${cases.length} cases passed.`);
}

function check() {
    const read = path => readFileSync(join(root, path), 'utf8');
    const problems = [];
    const polish = problemsInReadme('README.md', read('README.md'));
    const english = problemsInReadme('README.en.md', read('README.en.md'));
    problems.push(...polish.problems, ...english.problems);
    if (polish.stable !== english.stable) problems.push(`README files name different stable versions: ${polish.stable} and ${english.stable}`);

    const markdown = (folder, recursive = false) => readdirSync(join(root, folder), {
        recursive, withFileTypes: true
    }).filter(entry => entry.isFile() && entry.name.endsWith('.md'))
        .map(entry => relative(root, join(entry.parentPath, entry.name)).replaceAll('\\', '/'));
    const documents = [...markdown(''), ...markdown('docs', true), ...markdown('client', true),
        ...markdown('tools/archive', true)];
    let pairs = 0;
    for (const path of documents) {
        const text = read(path);
        problems.push(...brokenLinks(path, text, target => {
            const full = normalize(join(root, dirname(path), decodeURIComponent(target)));
            return !relative(root, full).startsWith('..') && existsSync(full);
        }));
        const translated = path.replace(/\.md$/, '.en.md');
        if (path.endsWith('.en.md') || !documents.includes(translated)) continue;
        ++pairs;
        problems.push(...problemsInPair(path, text, read(translated)));
    }

    const project = read('CMakeLists.txt').match(/project\([^)]*VERSION\s+(\d+\.\d+\.\d+)/s)?.[1];
    const installation = read('client/powershell/Test-DevBridgeInstallation.ps1');
    const versions = {
        'CMakeLists.txt': project,
        'docs/api-commands.json': JSON.parse(read('docs/api-commands.json')).native_version,
        'Test-DevBridgeInstallation.ps1 expected version': installation.match(/ExpectedPluginVersion = '([\d.]+)'/)?.[1],
        'Test-DevBridgeInstallation.ps1 distribution version': installation.match(/distribution_version='([\d.]+)'/)?.[1]
    };
    for (const [source, version] of Object.entries(versions))
        if (!version || version !== project) problems.push(`${source} names plugin version ${version}, CMakeLists.txt names ${project}`);

    if (problems.length) throw new Error(problems.join('\n'));
    console.log(`Documentation: stable version ${polish.stable}, plugin version ${project}, ${pairs} language pairs, ${documents.length} documents.`);
}

try {
    if (process.argv.includes('--self-test')) selfTest();
    check();
} catch (error) {
    console.error(error.message);
    process.exit(1);
}
