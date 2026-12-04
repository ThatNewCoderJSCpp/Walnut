const vscode = require('vscode');
const childProcess = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');
const designer = require('./color-designer');

const tokenTypes = ['namespace', 'class', 'struct', 'enum', 'type', 'typeParameter', 'concept', 'function', 'method', 'variable', 'parameter', 'property', 'enumMember', 'operator', 'unresolved', 'macro'];
const tokenModifiers = ['declaration', 'overloaded', 'templateQualifier', 'variableTemplate'];
const legend = new vscode.SemanticTokensLegend(tokenTypes, tokenModifiers);

const categories = {
    'declarations': { tm: ['meta.declaration.variable.name.walnut'], sem: ['variable.declaration', 'parameter.declaration', 'property.declaration'] },
    'variables': { tm: ['variable.other.readwrite.walnut'], sem: ['variable', 'parameter', 'property'] },
    'variable templates': { sem: ['variable.variableTemplate', 'property.variableTemplate'] },
    'unresolved': { sem: ['unresolved'] },
    'self': { tm: ['variable.language.self.walnut'] },
    'cast expressions': { tm: ['keyword.operator.cast.walnut'] },
    'this': { tm: ['variable.language.this.walnut'] },
    'built-in operators': { tm: ['keyword.operator.walnut', 'keyword.operator.arrow.walnut', 'keyword.operator.word.walnut'] },
    'overloaded operators': { tm: ['entity.name.function.operator.walnut'], sem: ['operator.overloaded'] },
    'functions': { tm: ['entity.name.function.walnut', 'entity.name.function.call.walnut'], sem: ['function', 'method'] },
    'template scopes': { tm: ['entity.name.function.template.walnut'], sem: ['*.templateQualifier'] },
    'types': { tm: ['entity.name.type.walnut'], sem: ['class', 'struct', 'enum', 'type', 'typeParameter', 'concept'] },
    'built-in types': { tm: ['storage.type.primitive.walnut'] },
    'namespaces': { tm: ['entity.name.namespace.walnut'], sem: ['namespace'] },
    'enum members': { sem: ['enumMember'] },
    'keywords': { tm: ['storage.type.walnut', 'storage.type.function.walnut', 'storage.type.namespace.walnut', 'storage.type.operator.walnut', 'storage.modifier.walnut'] },
    'control keywords': { tm: ['keyword.control.walnut', 'keyword.control.end.walnut'] },
    'constants': { tm: ['constant.language.walnut'] },
    'strings': { tm: ['string.quoted.double.walnut', 'string.quoted.single.walnut', 'string.interpolated.walnut'] },
    'escapes': { tm: ['constant.character.escape.walnut'] },
    'numbers': { tm: ['constant.numeric.decimal.walnut', 'constant.numeric.hex.walnut', 'constant.numeric.octal.walnut', 'constant.numeric.binary.walnut'] },
    'number suffixes': { tm: ['constant.numeric.suffix.walnut'] },
    'comments': { tm: ['comment.line.double-slash.walnut', 'comment.block.walnut'] },
    'preprocessor': { tm: ['meta.preprocessor.walnut', 'keyword.control.directive.walnut'] }
};

const squiggleColors = {
    'error underlines': 'editorError.foreground',
    'warning underlines': 'editorWarning.foreground'
};

const editorStyles = ['error lines'];

const keywordWords = new Set([
    'self', 'this',
    'fallthrough', 'co_return', 'co_yield', 'co_await', 'from', 'match', 'has', 'not', 'safe', 'compile', 'continue', 'default', 'repeat', 'return', 'switch', 'await', 'break', 'catch', 'label', 'throw', 'while', 'case', 'down', 'else', 'goto', 'then', 'end', 'for', 'try', 'as', 'do', 'if', 'in', 'is', 'invalidate',
    'constructor', 'destructor', 'namespace', 'function', 'inherits', 'operator', 'requires', 'template', 'typename', 'concept', 'extends', 'include', 'inherit', 'typedef', 'define', 'export', 'import', 'module', 'struct', 'class', 'union', 'using', 'enum', 'def', 'let',
    'thread_local', 'threadlocal', 'no_discard', 'threadsafe', 'automatic', 'consteval', 'constexpr', 'constinit', 'nodiscard', 'protected', 'abstract', 'constant', 'explicit', 'implicit', 'noexcept', 'override', 'volatile', 'hoisted', 'mutable', 'final', 'private', 'virtual', 'extern', 'friend', 'global', 'hidden', 'inline', 'public', 'static', 'async', 'const', 'hoist', 'local', 'lazy',
    'string_view', 'strv', 'character', 'iterable', 'unsigned', 'variable', 'boolean', 'decimal', 'dynamic', 'floater', 'integer', 'special', 'variant', 'double', 'string', 'array', 'float', 'short', 'auto', 'bool', 'char', 'long', 'text', 'void', 'any', 'arr', 'dec', 'int', 'str', 'txt', 'var',
    'indeterminate', 'undefined', 'infinity', 'nullptr', 'FALSE', 'False', 'false', 'TRUE', 'True', 'true', 'inf', 'nan',
    'reinterpret_cast', 'dynamic_cast', 'static_cast', 'const_cast', 'bit_cast', 'bitcast',
    'discard_no_discard', 'discard_nodiscard', 'discard_const', 'static_assert', 'align_as', 'align_of', 'count_of', 'decltype', 'alignas', 'alignof', 'countof', 'size_of', 'type_id', 'type_of', 'delete', 'sizeof', 'typeid', 'typeof', 'new'
]);

const wholeLineWords = new Set(['import', 'include']);
const labelWords = new Set(['goto', 'label']);

const themeKeys = new Set(['extends', 'name', '$schema']);
const overloadPages = new Map();
const linkResults = new Map();

const rulePrefix = 'Walnut: ';
const semanticSuffix = ':walnut';
const semanticSuffixes = [semanticSuffix, ':walnut-header'];
const walnutSelector = [{ language: 'walnut' }, { language: 'walnut-header' }];
const squiggleStateKey = 'walnut.squiggleColors';

let extensionContext = null;
let errorLineDecoration = null;
const errorLines = new Map();
let extensionPath = '';
let output = null;
let diagnostics = null;
let warnedMissingCompiler = false;
let lastColorsError = '';
let watchedColorsFile = '';
let applyTimer = null;
const lastResults = new Map();
const running = new Map();
const tokensChanged = new vscode.EventEmitter();

function settings() {
    return vscode.workspace.getConfiguration('walnut');
}

function log(text) {
    if (output) output.appendLine(text);
}

function findOnPath(name) {
    if (path.isAbsolute(name) || name.includes('/') || name.includes('\\')) return fs.existsSync(name) ? path.resolve(name) : '';
    const exts = process.platform === 'win32' ? ['', '.exe', '.cmd', '.bat'] : [''];

    for (const dir of (process.env.PATH || '').split(path.delimiter)) {
        if (!dir) continue;

        for (const ext of exts) {
            const candidate = path.join(dir, name + ext);

            try {
                if (fs.statSync(candidate).isFile()) return candidate;
            } catch (e) {
            }
        }
    }

    return '';
}

function compilerPath() {
    const configured = (settings().get('compilerPath') || '').trim();
    return configured || 'walnut';
}

function repoColorsFile() {
    const compiler = findOnPath(compilerPath());
    if (!compiler) return '';
    let dir;

    try {
        dir = path.dirname(fs.realpathSync(compiler));
    } catch (e) {
        return '';
    }

    for (let i = 0; i < 6; ++i) {
        const candidate = path.join(dir, 'Tools', 'vscode-walnut', 'colors.json');
        if (fs.existsSync(candidate)) return candidate;
        const parent = path.dirname(dir);
        if (parent === dir) break;
        dir = parent;
    }

    return '';
}

function colorsFile() {
    const configured = (settings().get('colorsFile') || '').trim();
    if (configured) return configured;
    return repoColorsFile() || path.join(extensionPath, 'colors.json');
}

function isBundledColorsFile(file) {
    return path.resolve(file) === path.resolve(path.join(extensionPath, 'colors.json'));
}

function styleOf(value) {
    if (typeof value === 'string') return value.trim() ? { foreground: value.trim() } : null;
    if (!value || typeof value !== 'object') return null;
    const style = {};
    if (typeof value.color === 'string' && value.color.trim()) style.foreground = value.color.trim();
    const font = [];
    if (value.bold) font.push('bold');
    if (value.italic) font.push('italic');
    if (value.underline) font.push('underline');
    if (font.length || value.bold === false || value.italic === false || value.underline === false) style.fontStyle = font.join(' ');
    return Object.keys(style).length ? style : null;
}

function semanticStyleOf(style) {
    const out = {};
    if (style.foreground) out.foreground = style.foreground;
    if (style.fontStyle !== undefined) {
        out.bold = style.fontStyle.includes('bold');
        out.italic = style.fontStyle.includes('italic');
        out.underline = style.fontStyle.includes('underline');
    }
    return out;
}

function readColors(file) {
    const text = fs.readFileSync(file, 'utf8').replace(/^﻿/, '');
    const data = JSON.parse(text);
    if (!data || typeof data !== 'object' || Array.isArray(data)) throw new Error('the file should hold one { ... } object of "name": "#RRGGBB" pairs');
    return data;
}

function knownColorNames() {
    return Object.keys(categories).concat(Object.keys(squiggleColors), editorStyles);
}

function themeFolders() {
    const folders = [];
    const file = colorsFile();
    if (file && !isBundledColorsFile(file)) folders.push(path.join(path.dirname(file), 'color-themes'));
    const bundled = path.join(extensionPath, 'color-themes');
    if (!folders.some(f => path.resolve(f) === path.resolve(bundled))) folders.push(bundled);
    return folders;
}

function listThemes() {
    const themes = new Map();

    for (const folder of themeFolders()) {
        let names = [];

        try {
            names = fs.readdirSync(folder);
        } catch (e) {
            continue;
        }

        for (const name of names.sort()) {
            if (!name.toLowerCase().endsWith('.json')) continue;
            const file = path.join(folder, name);
            let label = name.slice(0, -5);

            try {
                const data = readColors(file);
                if (typeof data.name === 'string' && data.name.trim()) label = data.name.trim();
            } catch (e) {
            }

            if (!themes.has(label)) themes.set(label, file);
        }
    }

    return themes;
}

function resolveColors(data, seen) {
    const out = {};

    if (typeof data.extends === 'string' && data.extends.trim()) {
        const name = data.extends.trim();
        const file = listThemes().get(name);
        if (!file) throw new Error(`there is no color theme named "${name}" to extend`);
        const key = path.resolve(file);
        if (seen.has(key)) throw new Error(`the color theme "${name}" ends up extending itself`);
        seen.add(key);
        Object.assign(out, resolveColors(readColors(file), seen));
    }

    for (const [name, value] of Object.entries(data)) if (!themeKeys.has(name)) out[name] = value;
    return out;
}

function chosenTheme() {
    return (settings().get('colorTheme') || '').trim();
}

function activeColorsFile() {
    const theme = chosenTheme();

    if (theme) {
        const file = listThemes().get(theme);
        if (file) return file;
        log(`Walnut: there is no color theme named "${theme}", so colors.json is used`);
    }

    return colorsFile();
}

function colorsFrom(file) {
    return resolveColors(readColors(file), new Set([path.resolve(file)]));
}

function sameJson(a, b) {
    return JSON.stringify(a) === JSON.stringify(b);
}

let applyQueue = Promise.resolve();

function applyColors(showErrors, override) {
    applyQueue = applyQueue.then(() => applyColorsNow(showErrors, override)).catch(e => log(`Walnut couldn't apply the colors: ${e && e.message ? e.message : e}`));
    return applyQueue;
}

async function applyColorsNow(showErrors, override) {
    const config = vscode.workspace.getConfiguration('editor');
    const enabled = settings().get('colors.enabled', true);
    let colors = {};

    if (override) {
        colors = override;
    } else if (enabled) {
        const file = activeColorsFile();

        try {
            colors = colorsFrom(file);
            lastColorsError = '';
        } catch (e) {
            const message = `Walnut couldn't read the colors file ${file}: ${e.message}`;
            log(message);
            if (showErrors || message !== lastColorsError) vscode.window.showWarningMessage(message);
            lastColorsError = message;
            return;
        }

        const known = knownColorNames();

        for (const name of Object.keys(colors)) {
            if (!known.includes(name)) {
                const message = `Walnut colors: "${name}" in ${file} isn't a color name, so it does nothing; the names are: ${known.join(', ')}`;
                log(message);
                if (showErrors) vscode.window.showWarningMessage(message);
            }
        }
    }

    setErrorLineStyle(colors['error lines']);

    const textMateRules = [];
    const semanticRules = {};

    for (const [name, category] of Object.entries(categories)) {
        const style = styleOf(colors[name]);
        if (!style) continue;
        if (category.tm) textMateRules.push({ name: rulePrefix + name, scope: category.tm, settings: style });
        if (category.sem) for (const selector of category.sem) for (const suffix of semanticSuffixes) semanticRules[selector + suffix] = semanticStyleOf(style);
    }

    const tokenColors = Object.assign({}, config.inspect('tokenColorCustomizations').globalValue || {});
    const keptRules = (tokenColors.textMateRules || []).filter(r => !(r && typeof r.name === 'string' && r.name.startsWith(rulePrefix)));
    const newTokenColors = Object.assign({}, tokenColors, { textMateRules: keptRules.concat(textMateRules) });
    if (!newTokenColors.textMateRules.length) delete newTokenColors.textMateRules;

    const semanticColors = Object.assign({}, config.inspect('semanticTokenColorCustomizations').globalValue || {});
    const keptSemantic = {};
    for (const [key, value] of Object.entries(semanticColors.rules || {})) if (!semanticSuffixes.some(suffix => key.endsWith(suffix))) keptSemantic[key] = value;
    const newSemanticColors = Object.assign({}, semanticColors, { rules: Object.assign(keptSemantic, semanticRules) });
    if (!Object.keys(newSemanticColors.rules).length) delete newSemanticColors.rules;

    try {
        if (!sameJson(newTokenColors, tokenColors)) await config.update('tokenColorCustomizations', Object.keys(newTokenColors).length ? newTokenColors : undefined, vscode.ConfigurationTarget.Global);
        if (!sameJson(newSemanticColors, semanticColors)) await config.update('semanticTokenColorCustomizations', Object.keys(newSemanticColors).length ? newSemanticColors : undefined, vscode.ConfigurationTarget.Global);
        await applySquiggleColors(colors);
    } catch (e) {
        log(`Walnut couldn't save the colors to your settings: ${e.message}`);
    }
}

function colorOf(value) {
    if (typeof value === 'string') return value.trim();
    if (value && typeof value === 'object' && typeof value.color === 'string') return value.color.trim();
    return '';
}

async function applySquiggleColors(colors) {
    const config = vscode.workspace.getConfiguration('workbench');
    const current = Object.assign({}, config.inspect('colorCustomizations').globalValue || {});
    const ours = Object.assign({}, extensionContext.globalState.get(squiggleStateKey, {}));
    const updated = Object.assign({}, current);

    for (const [name, key] of Object.entries(squiggleColors)) {
        const wanted = colorOf(colors[name]);

        if (wanted) {
            updated[key] = wanted;
            ours[key] = wanted;
        } else if (ours[key] !== undefined) {
            if (updated[key] === ours[key]) delete updated[key];
            delete ours[key];
        }
    }

    await extensionContext.globalState.update(squiggleStateKey, ours);
    if (!sameJson(updated, current)) await config.update('colorCustomizations', Object.keys(updated).length ? updated : undefined, vscode.ConfigurationTarget.Global);
}

function setErrorLineStyle(value) {
    if (errorLineDecoration) errorLineDecoration.dispose();
    errorLineDecoration = null;
    const options = {};

    if (typeof value === 'string') {
        if (value.trim()) options.color = value.trim();
    } else if (value && typeof value === 'object') {
        if (typeof value.color === 'string' && value.color.trim()) options.color = value.color.trim();
        if (typeof value.background === 'string' && value.background.trim()) options.backgroundColor = value.background.trim();
        if (value.bold) options.fontWeight = 'bold';
        if (value.italic) options.fontStyle = 'italic';
        if (value.underline) options.textDecoration = 'underline';
    }

    if (Object.keys(options).length) {
        options.isWholeLine = true;
        options.rangeBehavior = vscode.DecorationRangeBehavior.ClosedClosed;
        errorLineDecoration = vscode.window.createTextEditorDecorationType(options);
    }

    showErrorLines();
}

function showErrorLines() {
    if (!errorLineDecoration) return;

    for (const editor of vscode.window.visibleTextEditors) {
        const lines = errorLines.get(editor.document.uri.toString()) || [];
        const ranges = [];

        for (const line of lines) {
            if (line >= editor.document.lineCount) continue;
            ranges.push(editor.document.lineAt(line).range);
        }

        editor.setDecorations(errorLineDecoration, ranges);
    }
}

let inactiveDecoration = null;
const inactiveRanges = new Map();

function inactiveType() {
    if (!inactiveDecoration) inactiveDecoration = vscode.window.createTextEditorDecorationType({ opacity: '0.45' });
    return inactiveDecoration;
}

function setInactive(document, result) {
    const list = [];
    if (settings().get('dimInactiveCode', true)) {
        for (const r of result.inactive || []) {
            if (!Array.isArray(r) || r.length < 2) continue;
            const first = Math.max(0, r[0]);
            const last = Math.min(document.lineCount - 1, r[1]);
            if (last < first) continue;
            list.push(new vscode.Range(first, 0, last, document.lineAt(last).range.end.character));
        }
    }
    inactiveRanges.set(document.uri.toString(), list);
    showInactive();
}

function showInactive() {
    for (const editor of vscode.window.visibleTextEditors) {
        const list = inactiveRanges.get(editor.document.uri.toString());
        if (list) editor.setDecorations(inactiveType(), list);
    }
}

function setErrorLines(document, lines) {
    const key = document.uri.toString();
    if (lines.length) errorLines.set(key, lines); else errorLines.delete(key);
    showErrorLines();
}

function scheduleApply() {
    if (applyTimer) clearTimeout(applyTimer);
    applyTimer = setTimeout(() => { applyTimer = null; applyColors(false); }, 150);
}

function watchColors() {
    const file = settings().get('colors.enabled', true) ? activeColorsFile() : '';
    if (file === watchedColorsFile) return;
    if (watchedColorsFile) fs.unwatchFile(watchedColorsFile);
    watchedColorsFile = file;
    if (file) fs.watchFile(file, { interval: 1000 }, scheduleApply);
}

async function removeColors() {
    await vscode.workspace.getConfiguration('walnut').update('colors.enabled', false, vscode.ConfigurationTarget.Global);
    await applyColors(false);
    watchColors();
    vscode.window.showInformationMessage('Walnut colors were removed from your settings. Run "Walnut: Edit Colors" to turn them back on.');
}

async function chooseColorsFile() {
    const picked = await vscode.window.showOpenDialog({ canSelectMany: false, openLabel: 'Use these colors', filters: { 'Walnut colors': ['json'] } });
    if (!picked || !picked.length) return;
    await settings().update('colorsFile', picked[0].fsPath, vscode.ConfigurationTarget.Global);
}

async function editColors() {
    if (!settings().get('colors.enabled', true)) await settings().update('colors.enabled', true, vscode.ConfigurationTarget.Global);
    const file = activeColorsFile();

    if (isBundledColorsFile(file)) {
        const choice = await vscode.window.showInformationMessage(
            'These are the colors that came with the extension, and changes to them are lost when it is reinstalled. To keep your own colors, pick the colors.json in your Walnut folder (Walnut/Tools/vscode-walnut/colors.json).',
            'Choose File...', 'Edit Anyway');
        if (choice === 'Choose File...') { await chooseColorsFile(); return editColors(); }
        if (choice !== 'Edit Anyway') return;
    }

    const doc = await vscode.workspace.openTextDocument(file);
    await vscode.window.showTextDocument(doc);
}

function themeItems() {
    const items = [{ label: 'colors.json', description: 'your own colors file', theme: '' }];

    for (const [name, file] of listThemes()) {
        const bundled = path.resolve(path.dirname(file)) === path.resolve(path.join(extensionPath, 'color-themes'));
        items.push({ label: name, description: bundled ? 'came with the extension' : path.dirname(file), theme: name });
    }

    return items;
}

function themeFile(theme) {
    return theme ? listThemes().get(theme) : colorsFile();
}

async function chooseColorTheme() {
    const items = themeItems();
    const current = chosenTheme();
    const pick = vscode.window.createQuickPick();
    pick.items = items;
    pick.placeholder = 'Pick the Walnut colors (moving through the list previews them)';
    pick.activeItems = items.filter(i => i.theme === current);
    let accepted = false;

    pick.onDidChangeActive(active => {
        const item = active[0];
        if (!item) return;

        try {
            applyColors(false, colorsFrom(themeFile(item.theme)));
        } catch (e) {
            log(`Walnut couldn't preview "${item.label}": ${e.message}`);
        }
    });

    pick.onDidAccept(async () => {
        const item = pick.selectedItems[0] || pick.activeItems[0];
        accepted = true;
        pick.hide();
        if (!item) return;
        if (!settings().get('colors.enabled', true)) await settings().update('colors.enabled', true, vscode.ConfigurationTarget.Global);
        await settings().update('colorTheme', item.theme, vscode.ConfigurationTarget.Global);
        watchColors();
        await applyColors(true);
    });

    pick.onDidHide(() => {
        if (!accepted) applyColors(false);
        pick.dispose();
    });

    pick.show();
}

function orderedColors(colors) {
    const out = {};
    for (const name of knownColorNames()) if (colors[name] !== undefined) out[name] = colors[name];
    for (const [name, value] of Object.entries(colors)) if (out[name] === undefined) out[name] = value;
    return out;
}

async function writeColorsFile(file, colors, extra) {
    const data = Object.assign({}, extra || {}, orderedColors(colors));
    await fs.promises.mkdir(path.dirname(file), { recursive: true });
    await fs.promises.writeFile(file, JSON.stringify(data, null, 4) + '\n', 'utf8');
}

async function saveColorsAsTheme(colors) {
    const name = await vscode.window.showInputBox({
        prompt: 'Name the new Walnut color theme',
        placeHolder: 'Ocean',
        validateInput: v => !v.trim() ? 'Give the theme a name' : (/[\\/:*?"<>|]/.test(v) ? 'A theme name can\'t have \\ / : * ? " < > |' : null)
    });
    if (!name) return;

    if (!colors) {
        try {
            colors = colorsFrom(activeColorsFile());
        } catch (e) {
            vscode.window.showWarningMessage(`Walnut couldn't read the current colors: ${e.message}`);
            return;
        }
    }

    const folder = themeFolders()[0];
    const file = path.join(folder, name.trim() + '.json');

    if (fs.existsSync(file)) {
        const answer = await vscode.window.showWarningMessage(`There is already a theme file named ${path.basename(file)}. Replace it?`, { modal: true }, 'Replace');
        if (answer !== 'Replace') return;
    }

    try {
        await writeColorsFile(file, colors, { name: name.trim() });
    } catch (e) {
        vscode.window.showWarningMessage(`Walnut couldn't save ${file}: ${e.message}`);
        return;
    }

    const where = path.resolve(folder) === path.resolve(path.join(extensionPath, 'color-themes'))
        ? ' (inside the installed extension, so reinstalling it removes the file; pick your Walnut folder\'s colors.json with "Walnut: Choose Colors File..." to keep themes there)'
        : '';
    const choice = await vscode.window.showInformationMessage(`Saved the color theme "${name.trim()}" to ${file}${where}.`, 'Use It', 'Open File');
    if (choice === 'Use It') await settings().update('colorTheme', name.trim(), vscode.ConfigurationTarget.Global);
    if (choice === 'Open File') await vscode.window.showTextDocument(await vscode.workspace.openTextDocument(file));
}

function openColorDesigner() {
    designer.open({
        context: extensionContext,
        names: knownColorNames(),
        themes: () => themeItems().map(i => ({ label: i.label, theme: i.theme })),
        colorsOf: theme => colorsFrom(themeFile(theme)),
        current: () => ({ theme: chosenTheme(), colors: colorsFrom(activeColorsFile()) }),
        preview: colors => applyColors(false, colors),
        restore: () => applyColors(false),
        saveToColorsFile: async colors => {
            const file = colorsFile();

            if (isBundledColorsFile(file)) {
                const choice = await vscode.window.showWarningMessage('This would save into the colors file that came with the extension, which is replaced when it is reinstalled. Pick the colors.json in your Walnut folder first?', 'Choose File...', 'Save Anyway');
                if (choice === 'Choose File...') { await chooseColorsFile(); return saveDesignerColors(colors); }
                if (choice !== 'Save Anyway') return false;
            }

            return saveDesignerColors(colors);
        },
        saveAsTheme: colors => saveColorsAsTheme(colors)
    });
}

async function saveDesignerColors(colors) {
    const file = colorsFile();

    try {
        await writeColorsFile(file, colors);
    } catch (e) {
        vscode.window.showWarningMessage(`Walnut couldn't save ${file}: ${e.message}`);
        return false;
    }

    if (chosenTheme()) await settings().update('colorTheme', '', vscode.ConfigurationTarget.Global);
    watchColors();
    await applyColors(true);
    vscode.window.showInformationMessage(`Saved the colors to ${file}.`);
    return true;
}

async function chooseCompiler() {
    const picked = await vscode.window.showOpenDialog({ canSelectMany: false, openLabel: 'Use this compiler' });
    if (!picked || !picked.length) return;
    await settings().update('compilerPath', picked[0].fsPath, vscode.ConfigurationTarget.Global);
    warnedMissingCompiler = false;
    tokensChanged.fire();
}

function documentPath(document) {
    if (document.uri.scheme === 'file') return document.uri.fsPath;
    const base = vscode.workspace.workspaceFolders && vscode.workspace.workspaceFolders.length ? vscode.workspace.workspaceFolders[0].uri.fsPath : os.tmpdir();
    return path.join(base, 'untitled.wal');
}

function runCompiler(document, cancel) {
    return new Promise((resolve, reject) => {
        const file = documentPath(document);
        const args = ['highlight', file, '--stdin'].concat(settings().get('extraArguments') || []);
        let child;

        try {
            child = childProcess.spawn(compilerPath(), args, { cwd: path.dirname(file), windowsHide: true });
        } catch (e) {
            reject(e);
            return;
        }

        const key = document.uri.toString();
        const previous = running.get(key);
        if (previous) previous.kill();
        running.set(key, child);

        let stdout = '';
        let stderr = '';
        let done = false;
        const finish = (fn) => { if (done) return; done = true; if (running.get(key) === child) running.delete(key); fn(); };
        const stop = cancel.onCancellationRequested(() => { child.kill(); finish(() => reject(new vscode.CancellationError())); });

        child.stdout.setEncoding('utf8');
        child.stderr.setEncoding('utf8');
        child.stdout.on('data', d => { stdout += d; });
        child.stderr.on('data', d => { stderr += d; });
        child.on('error', e => { stop.dispose(); finish(() => reject(e)); });
        child.on('close', code => {
            stop.dispose();
            finish(() => {
                const start = stdout.indexOf('{');
                if (start < 0) { reject(new Error(`the compiler printed no result (exit code ${code})${stderr ? ': ' + stderr.trim() : ''}`)); return; }

                try {
                    resolve(JSON.parse(stdout.slice(start)));
                } catch (e) {
                    reject(new Error(`the compiler's result couldn't be read: ${e.message}`));
                }
            });
        });

        child.stdin.on('error', () => {});
        child.stdin.end(document.getText(), 'utf8');
    });
}

function cleanMessage(message) {
    return message.replace(/ on line \d+:/, ':');
}

function publishDiagnostics(document, result) {
    if (!settings().get('diagnostics', true)) { diagnostics.delete(document.uri); setErrorLines(document, []); return; }
    const list = [];
    const lines = new Set();

    for (const d of result.diagnostics || []) {
        const line = Math.min(Math.max(d.line || 0, 0), document.lineCount - 1);
        const text = document.lineAt(line);
        let range;

        if (d.len > 0) {
            range = new vscode.Range(line, d.col, line, Math.min(d.col + d.len, text.range.end.character));
        } else {
            range = new vscode.Range(line, text.firstNonWhitespaceCharacterIndex, line, text.range.end.character);
        }

        const severity = d.severity === 'warning' ? vscode.DiagnosticSeverity.Warning : vscode.DiagnosticSeverity.Error;
        const diagnostic = new vscode.Diagnostic(range, cleanMessage(d.message || ''), severity);
        diagnostic.source = 'walnut';
        list.push(diagnostic);
        if (severity === vscode.DiagnosticSeverity.Error) lines.add(line);
    }

    diagnostics.set(document.uri, list);
    setErrorLines(document, Array.from(lines));
}

const hoverResults = new Map();
const maxHoverText = 400;

function storeHovers(document, result) {
    const key = document.uri.toString();
    if (!Array.isArray(result.hovers)) return;
    if (!result.semantic && hoverResults.has(key)) return;
    const byLine = new Map();

    for (const h of result.hovers) {
        if (!h || typeof h.line !== 'number' || h.line >= document.lineCount || !(h.len > 0)) continue;
        const range = new vscode.Range(h.line, h.col, h.line, h.col + h.len);
        const entry = { range, text: document.getText(range), hover: h };
        if (!byLine.has(h.line)) byLine.set(h.line, []);
        byLine.get(h.line).push(entry);
    }

    hoverResults.set(key, byLine);
}

function shorten(text) {
    return text.length > maxHoverText ? text.slice(0, maxHoverText) + '…' : text;
}

function inlineCode(text) {
    text = shorten(text);
    const runs = text.match(/`+/g) || [];
    const fence = '`'.repeat(runs.reduce((most, r) => Math.max(most, r.length), 0) + 1);
    const pad = text.startsWith('`') || text.endsWith('`') ? ' ' : '';
    return fence + pad + text + pad + fence;
}

function overloadKey(uri, line, col) {
    return `${uri}#${line}:${col}`;
}

function hoverMarkdown(h, uri) {
    const md = new vscode.MarkdownString();
    const overloads = uri && Array.isArray(h.overloads) && h.overloads.length > 1 ? h.overloads : null;
    const page = overloads ? (overloadPages.get(overloadKey(uri, h.line, h.col)) || 0) % overloads.length : 0;

    if (overloads) {
        const args = encodeURIComponent(JSON.stringify([uri, h.line, h.col]));
        md.isTrusted = true;
        md.supportThemeIcons = true;
        md.appendCodeblock(shorten(overloads[page]), 'walnut');
        md.appendMarkdown(`[$(chevron-left)](command:walnut.previousOverload?${args} "Previous overload") ${page + 1} of ${overloads.length} [$(chevron-right)](command:walnut.nextOverload?${args} "Next overload")`);
        if (h.guess) md.appendMarkdown('  \n*Can\'t be decided here, so these are the candidates, most likely first.*');
        if (page > 0) return md;
        md.appendMarkdown('  \n');
    } else if (h.code) {
        md.appendCodeblock(shorten(h.code), 'walnut');
        if (h.guess) md.appendMarkdown('*Can\'t be decided here; this is the most likely match.*  \n');
    }

    const lines = [];

    const add = (one, many, items) => {
        if (!Array.isArray(items) || !items.length) return;
        lines.push(`**${items.length > 1 ? many : one}:** ` + items.map(inlineCode).join(', '));
    };

    if (h.expansion) {
        md.appendMarkdown('**Expands to:**');
        md.appendCodeblock(shorten(h.expansion), 'walnut');
    }
    if (h.doc) md.appendMarkdown(h.doc + '  \n');
    add('Type', 'Types', h.types);
    add('Value', 'Values', h.values);
    add('Result', 'Results', h.results);
    if (lines.length) md.appendMarkdown(lines.join('  \n'));
    return md;
}

const hoverProvider = {
    provideHover(document, position) {
        if (!settings().get('hover', true)) return null;
        const byLine = hoverResults.get(document.uri.toString());
        const entries = byLine && byLine.get(position.line);
        if (!entries) return null;

        for (const e of entries) {
            if (position.character < e.range.start.character || position.character >= e.range.end.character) continue;
            if (document.getText(e.range) !== e.text) continue;
            return new vscode.Hover(hoverMarkdown(e.hover, document.uri.toString()), e.range);
        }

        return null;
    }
};

async function stepOverload(delta, uri, line, col) {
    const byLine = hoverResults.get(uri);
    const entries = byLine && byLine.get(line);
    const entry = entries && entries.find(e => e.hover.col === col);
    if (!entry || !Array.isArray(entry.hover.overloads) || entry.hover.overloads.length < 2) return;
    const count = entry.hover.overloads.length;
    const key = overloadKey(uri, line, col);
    overloadPages.set(key, ((overloadPages.get(key) || 0) + delta + count) % count);
    let editor = vscode.window.visibleTextEditors.find(e => e.document.uri.toString() === uri);
    if (!editor) return;
    if (vscode.window.activeTextEditor !== editor) editor = await vscode.window.showTextDocument(editor.document, editor.viewColumn);
    const at = new vscode.Position(line, col);
    editor.selection = new vscode.Selection(at, at);
    await vscode.commands.executeCommand('editor.action.showHover');
}

function storeLinks(document, result) {
    const key = document.uri.toString();
    if (!Array.isArray(result.links) || !Array.isArray(result.locations)) return;
    if (!result.semantic && linkResults.has(key)) return;
    const byLine = new Map();

    for (const k of result.links) {
        if (!Array.isArray(k) || k.length < 5 || k[0] >= document.lineCount || !(k[2] > 0)) continue;
        const range = new vscode.Range(k[0], k[1], k[0], k[1] + k[2]);
        const definition = result.locations[k[3]];
        if (!definition) continue;
        const declarations = (k[4] || []).map(i => result.locations[i]).filter(Boolean);
        if (!byLine.has(k[0])) byLine.set(k[0], []);
        byLine.get(k[0]).push({ range, text: document.getText(range), definition, declarations });
    }

    linkResults.set(key, byLine);
}

function libraryFile(file) {
    const root = '<walnut>/';
    if (!file.startsWith(root)) return file;
    const rest = file.slice(root.length);
    const compiler = findOnPath(compilerPath());
    if (!compiler) return '';
    let dir;

    try {
        dir = path.dirname(fs.realpathSync(compiler));
    } catch (e) {
        return '';
    }

    for (let i = 0; i < 6; ++i) {
        for (const folder of ['Library', 'library', path.join('share', 'walnut', 'Library')]) {
            const candidate = path.join(dir, folder, rest);
            if (fs.existsSync(candidate)) return candidate;
        }
        const parent = path.dirname(dir);
        if (parent === dir) break;
        dir = parent;
    }

    return extractedLibraryFile(compiler, rest);
}

function extractedLibraryFile(compiler, rest) {
    let stamp = compiler;

    try {
        const info = fs.statSync(compiler);
        stamp += `#${info.size}#${info.mtimeMs}`;
    } catch (e) {
        return '';
    }

    const hash = require('crypto').createHash('sha1').update(stamp).digest('hex').slice(0, 16);
    const dir = path.join(os.tmpdir(), 'walnut-library', hash);
    const target = path.join(dir, rest);
    if (fs.existsSync(target)) return target;
    if (fs.existsSync(path.join(dir, '.done'))) return '';

    try {
        fs.mkdirSync(dir, { recursive: true });
        childProcess.execFileSync(compiler, ['library', '--extract', dir], { stdio: 'ignore', timeout: 20000 });
    } catch (e) {
    }

    try {
        fs.writeFileSync(path.join(dir, '.done'), '');
    } catch (e) {
    }

    return fs.existsSync(target) ? target : '';
}

function locationOf(document, place) {
    const [file, line, col, len] = place;
    let uri = document.uri;

    if (file) {
        const real = libraryFile(file);
        if (!real) return null;
        uri = vscode.Uri.file(real);
    }

    return new vscode.Location(uri, new vscode.Range(line, col, line, col + len));
}

function linkAt(document, position) {
    const byLine = linkResults.get(document.uri.toString());
    const entries = byLine && byLine.get(position.line);
    if (!entries) return null;

    for (const e of entries) {
        if (position.character < e.range.start.character || position.character > e.range.end.character) continue;
        if (document.getText(e.range) !== e.text) continue;
        return e;
    }

    return null;
}

const definitionProvider = {
    provideDefinition(document, position) {
        const link = linkAt(document, position);
        if (!link) return null;
        const definition = locationOf(document, link.definition);
        const declarations = link.declarations.map(d => locationOf(document, d)).filter(Boolean);
        const onDefinition = definition && definition.uri.toString() === document.uri.toString() && definition.range.contains(position);
        if (onDefinition && declarations.length) return declarations;
        return definition;
    }
};

const declarationProvider = {
    provideDeclaration(document, position) {
        const link = linkAt(document, position);
        if (!link) return null;
        const declarations = link.declarations.map(d => locationOf(document, d)).filter(Boolean);
        return declarations.length ? declarations : locationOf(document, link.definition);
    }
};

function scanNames(text) {
    const names = [];
    const n = text.length;
    let i = 0;
    let line = 0;
    let lineStart = 0;
    let lineHasCode = false;
    let previous = '';
    let beforePrevious = '';
    const newline = () => { ++line; lineStart = i + 1; lineHasCode = false; previous = ''; beforePrevious = ''; };
    const isStart = ch => (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch === '_';
    const isDigit = ch => ch >= '0' && ch <= '9';
    const isPart = ch => isStart(ch) || isDigit(ch);
    const toLineEnd = () => { while (i < n && text[i] !== '\n') ++i; };

    while (i < n) {
        const c = text[i];

        if (c === '\n') { newline(); ++i; continue; }

        if (c === '/' && text[i + 1] === '/') { toLineEnd(); continue; }

        if (c === '/' && text[i + 1] === '*') {
            let depth = 0;

            while (i < n) {
                if (text[i] === '/' && text[i + 1] === '*') { ++depth; i += 2; continue; }
                if (text[i] === '*' && text[i + 1] === '/') { --depth; i += 2; if (depth === 0) break; continue; }
                if (text[i] === '\n') newline();
                ++i;
            }

            continue;
        }

        if (c === '"' || c === '\'' || c === '`') {
            ++i;

            while (i < n) {
                const d = text[i];
                if (d === c) { ++i; break; }
                if (d === '\\') { i += 2; continue; }
                if (d === '\n') { if (c !== '`') break; newline(); }
                ++i;
            }

            lineHasCode = true;
            previous = '';
            beforePrevious = '';
            continue;
        }

        if (c === '#' && !lineHasCode) { toLineEnd(); continue; }

        if (isDigit(c)) {
            while (i < n && (isPart(text[i]) || text[i] === '.' || text[i] === '\'')) ++i;
            lineHasCode = true;
            previous = '';
            beforePrevious = '';
            continue;
        }

        if (isStart(c)) {
            const start = i;
            while (i < n && isPart(text[i])) ++i;
            const word = text.slice(start, i);

            if (wholeLineWords.has(word)) { toLineEnd(); continue; }

            const named = beforePrevious === 'end' || previous === 'end' || labelWords.has(previous);
            if (!keywordWords.has(word) && !named) names.push([line, start - lineStart, word.length]);

            beforePrevious = previous;
            previous = word;
            lineHasCode = true;
            continue;
        }

        if (c !== ' ' && c !== '\t' && c !== '\r') {
            lineHasCode = true;
            previous = '';
            beforePrevious = '';
        }

        ++i;
    }

    return names;
}

function addUnresolved(document, result) {
    if (!result.semantic || !settings().get('markUnresolved', true)) return;
    const tokens = result.tokens || [];
    if (tokens.some(t => t[3] === 'unresolved')) return;
    const covered = new Map();

    for (const [line, col, len] of tokens) {
        if (!covered.has(line)) covered.set(line, []);
        covered.get(line).push([col, col + len]);
    }

    for (const [line, col, len] of scanNames(document.getText())) {
        const spans = covered.get(line) || [];
        if (spans.some(([from, to]) => col < to && col + len > from)) continue;
        tokens.push([line, col, len, 'unresolved', []]);
    }

    tokens.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    result.tokens = tokens;
}

function buildTokens(result) {
    const builder = new vscode.SemanticTokensBuilder(legend);

    for (const entry of result.tokens || []) {
        const [line, col, len, type, mods] = entry;
        const typeIndex = tokenTypes.indexOf(type);
        if (typeIndex < 0 || len <= 0) continue;
        let bits = 0;
        for (const m of mods || []) { const i = tokenModifiers.indexOf(m); if (i >= 0) bits |= 1 << i; }
        builder.push(line, col, len, typeIndex, bits);
    }

    return builder.build();
}

function delay(ms, cancel) {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => { stop.dispose(); resolve(); }, ms);
        const stop = cancel.onCancellationRequested(() => { clearTimeout(timer); stop.dispose(); reject(new vscode.CancellationError()); });
    });
}

const provider = {
    onDidChangeSemanticTokens: tokensChanged.event,

    async provideDocumentSemanticTokens(document, cancel) {
        const key = document.uri.toString();
        if (!settings().get('semanticHighlighting', true)) { diagnostics.delete(document.uri); setErrorLines(document, []); return new vscode.SemanticTokensBuilder(legend).build(); }
        await delay(Math.max(0, settings().get('highlightDelay', 300)), cancel);
        const version = document.version;
        let result;

        try {
            result = await runCompiler(document, cancel);
        } catch (e) {
            if (e instanceof vscode.CancellationError) throw e;

            if (e && e.code === 'ENOENT') {
                if (!warnedMissingCompiler) {
                    warnedMissingCompiler = true;
                    vscode.window.showWarningMessage(
                        `Walnut can't find the compiler "${compilerPath()}", so it can only do basic coloring. Choose your walnut program (in Walnut's build folder) to turn on full coloring and error underlines.`,
                        'Choose Compiler...').then(choice => { if (choice) chooseCompiler(); });
                }
            } else {
                log(`Walnut highlighting failed: ${e && e.message ? e.message : e}`);
            }

            return new vscode.SemanticTokensBuilder(legend).build();
        }

        if (cancel.isCancellationRequested || document.version !== version) throw new vscode.CancellationError();
        publishDiagnostics(document, result);
        setInactive(document, result);
        storeHovers(document, result);
        storeLinks(document, result);

        if (!result.semantic && lastResults.has(key)) throw new vscode.CancellationError();
        addUnresolved(document, result);
        const tokens = buildTokens(result);
        lastResults.set(key, true);
        return tokens;
    }
};

function blockRanges(text) {
    const ranges = [];
    const open = [];
    const regions = [];
    const interpolations = [];
    let line = 0;
    let i = 0;
    const n = text.length;
    let lineStart = true;

    const fold = (start, end, kind) => {
        if (end > start) ranges.push(new vscode.FoldingRange(start, end, kind));
    };

    const closeBrace = () => {
        if (open.length === 0) return;
        const start = open.pop();
        fold(start, line - 1);
    };

    while (i < n) {
        const c = text[i];
        if (c === '\n') { line++; i++; lineStart = true; continue; }
        if (c === ' ' || c === '\t' || c === '\r') { i++; continue; }
        const wasLineStart = lineStart;
        lineStart = false;

        if (c === '/' && text[i + 1] === '/') {
            let end = text.indexOf('\n', i);
            if (end < 0) end = n;
            const comment = text.slice(i, end);
            if (wasLineStart && /^\/\/\s*#?region\b/.test(comment)) regions.push(line);
            else if (wasLineStart && /^\/\/\s*#?endregion\b/.test(comment) && regions.length) fold(regions.pop(), line, vscode.FoldingRangeKind.Region);
            i = end;
            continue;
        }

        if (c === '/' && text[i + 1] === '*') {
            const start = line;
            let end = text.indexOf('*/', i + 2);
            if (end < 0) end = n; else end += 2;
            for (let k = i; k < end; k++) if (text[k] === '\n') line++;
            fold(start, line, vscode.FoldingRangeKind.Comment);
            i = end;
            continue;
        }

        if (c === '"' || c === "'" || c === '`') {
            i++;
            while (i < n && text[i] !== c) {
                if (text[i] === '\\') { i += 2; continue; }
                if (c === '`' && text[i] === '$' && text[i + 1] === '{') { interpolations.push(open.length); open.push(line); i += 2; break; }
                if (text[i] === '\n') { if (c !== '`') break; line++; }
                i++;
            }
            if (i < n && text[i] === c) i++;
            continue;
        }

        if (/[0-9]/.test(c)) {
            while (i < n && /[0-9A-Za-z_.']/.test(text[i])) i++;
            continue;
        }

        if (/[A-Za-z_]/.test(c)) {
            while (i < n && /[A-Za-z0-9_]/.test(text[i])) i++;
            continue;
        }

        if (c === '{') { open.push(line); i++; continue; }

        if (c === '}') {
            i++;
            if (interpolations.length && interpolations[interpolations.length - 1] === open.length - 1) {
                interpolations.pop();
                open.pop();
                while (i < n && text[i] !== '`') {
                    if (text[i] === '\\') { i += 2; continue; }
                    if (text[i] === '$' && text[i + 1] === '{') { interpolations.push(open.length); open.push(line); i += 2; break; }
                    if (text[i] === '\n') line++;
                    i++;
                }
                if (i < n && text[i] === '`') i++;
                continue;
            }
            closeBrace();
            continue;
        }

        i++;
    }

    return ranges;
}

const foldingProvider = {
    provideFoldingRanges(document) {
        return blockRanges(document.getText());
    }
};

function braceBlocks(text) {
    const blocks = [];
    const open = [];
    const interpolations = [];
    let line = 0;
    let i = 0;
    const n = text.length;

    while (i < n) {
        const c = text[i];
        if (c === '\n') { line++; i++; continue; }
        if (c === '/' && text[i + 1] === '/') {
            let end = text.indexOf('\n', i);
            if (end < 0) end = n;
            i = end;
            continue;
        }
        if (c === '/' && text[i + 1] === '*') {
            let end = text.indexOf('*/', i + 2);
            if (end < 0) end = n; else end += 2;
            for (let k = i; k < end; k++) if (text[k] === '\n') line++;
            i = end;
            continue;
        }
        if (c === '"' || c === "'" || c === '`') {
            i++;
            while (i < n && text[i] !== c) {
                if (text[i] === '\\') { i += 2; continue; }
                if (c === '`' && text[i] === '$' && text[i + 1] === '{') { interpolations.push(open.length); open.push(null); i += 2; break; }
                if (text[i] === '\n') { if (c !== '`') break; line++; }
                i++;
            }
            if (i < n && text[i] === c) i++;
            continue;
        }
        if (/[0-9A-Za-z_]/.test(c)) {
            while (i < n && /[0-9A-Za-z_.']/.test(text[i]) && !(text[i] === '.' && /[A-Za-z_]/.test(c))) i++;
            continue;
        }
        if (c === '{') { open.push({ offset: i, line }); i++; continue; }
        if (c === '}') {
            i++;
            if (interpolations.length && interpolations[interpolations.length - 1] === open.length - 1) {
                interpolations.pop();
                open.pop();
                while (i < n && text[i] !== '`') {
                    if (text[i] === '\\') { i += 2; continue; }
                    if (text[i] === '$' && text[i + 1] === '{') { interpolations.push(open.length); open.push(null); i += 2; break; }
                    if (text[i] === '\n') line++;
                    i++;
                }
                if (i < n && text[i] === '`') i++;
                continue;
            }
            const start = open.pop();
            if (start) blocks.push({ open: start.offset, openLine: start.line, close: i - 1, closeLine: line });
            continue;
        }
        i++;
    }
    return blocks;
}

function blockHeader(lines, block, text) {
    const lineStart = text.lastIndexOf('\n', block.open - 1) + 1;
    let header = text.slice(lineStart, block.open);
    let first = block.openLine;
    const balance = s => { let d = 0; for (const ch of s) { if (ch === '(') d++; else if (ch === ')') d--; } return d; };
    let depth = balance(header);
    while (first > 0 && (header.trim() === '' || depth < 0)) {
        first--;
        const prev = lines[first].replace(/\/\/.*$/, '');
        if (prev.trim() === '' && header.trim() !== '') continue;
        header = prev + ' ' + header;
        depth = balance(header);
        if (header.trim() !== '' && depth >= 0) break;
    }
    return { first, header: header.replace(/\s+/g, ' ').replace(/^\s*\}\s*/, '').trim() };
}

function describeBlock(header) {
    const S = vscode.SymbolKind;
    let h = header.replace(/\[\[[^\]]*\]\]/g, ' ').replace(/\s+/g, ' ').trim();
    let m;
    if ((m = /^(?:export\s+)?(?:inline\s+)?namespace\s+([A-Za-z_][\w:]*)/.exec(h))) return { name: m[1], detail: 'namespace', kind: S.Namespace };
    if ((m = /^safe\b\s*(\(\s*\w+\s*\))?\s*$/.exec(h))) return { name: 'safe' + (m[1] ? m[1].replace(/\s+/g, '') : ''), detail: 'safe block', kind: S.Module };
    if ((m = /^extern\b\s*("[^"]*")?/.exec(h))) return { name: 'extern' + (m[1] ? ' ' + m[1] : ''), detail: 'extern block', kind: S.Module };
    if ((m = /\b(class|struct|union|interface)\s+([A-Za-z_]\w*)/.exec(h)) && !/\bfunction\b/.test(h.slice(0, m.index))) return { name: m[2], detail: m[1], kind: m[1] === 'struct' ? S.Struct : m[1] === 'interface' ? S.Interface : S.Class };
    if ((m = /\benum\s+(?:class\s+|struct\s+)?([A-Za-z_]\w*)/.exec(h))) return { name: m[1], detail: 'enum', kind: S.Enum };
    if ((m = /\bconcept\s+([A-Za-z_]\w*)/.exec(h))) return { name: m[1], detail: 'concept', kind: S.Interface };
    if ((m = /\bfunction\s+(operator\s*\([^)]*\)|[A-Za-z_][\w:<>,\s]*?)\s*(?:\(|<)/.exec(h)) || (m = /\bfunction\s+([A-Za-z_][\w:]*)/.exec(h))) return { name: m[1].trim(), detail: 'function', kind: S.Function };
    if ((m = /^operator\s*\(([^)]*)\)/.exec(h)) || (m = /\boperator\s*\(([^)]*)\)\s*function\b/.exec(h))) return { name: 'operator(' + m[1].trim() + ')', detail: 'operator', kind: S.Operator };
    if (/^(?:constructor|destructor)\b/.test(h)) return { name: h.split(/[\s(]/)[0], detail: '', kind: S.Constructor };
    if ((m = /^(else\s+if|if|else|for|while|do|switch|match|try|catch|loop|repeat|unless|until|defer|scope|lock|async|unsafe)\b/.exec(h))) return { name: h.length > 60 ? h.slice(0, 57) + '...' : h, detail: '', kind: S.Event, control: true };
    if (/\]\s*\([^)]*\)\s*(?:->[^{]*)?$/.test(h) || /\bfunction\s*\(/.test(h)) return { name: 'lambda', detail: '', kind: S.Function, control: true };
    return null;
}

function blockSymbols(document) {
    const text = document.getText();
    const lines = text.split('\n');
    const blocks = braceBlocks(text).filter(b => b.closeLine > b.openLine).sort((a, b) => a.open - b.open);
    const roots = [];
    const stack = [];
    for (const block of blocks) {
        while (stack.length && stack[stack.length - 1].block.close < block.open) stack.pop();
        const { first, header } = blockHeader(lines, block, text);
        const what = describeBlock(header);
        if (!what) continue;
        const endLine = Math.min(block.closeLine, document.lineCount - 1);
        const range = new vscode.Range(first, 0, endLine, document.lineAt(endLine).text.length);
        const openLine = document.lineAt(block.openLine).text;
        const nameAt = Math.max(0, openLine.search(/\S/));
        const selection = new vscode.Range(block.openLine, nameAt, block.openLine, Math.max(nameAt, openLine.length));
        const symbol = new vscode.DocumentSymbol(what.name || header, what.detail, what.kind, range, range.contains(selection) ? selection : range);
        const parent = stack.length ? stack[stack.length - 1].symbol : null;
        if (parent) parent.children.push(symbol); else roots.push(symbol);
        stack.push({ block, symbol });
    }
    return roots;
}

const symbolProvider = {
    provideDocumentSymbols(document) {
        return blockSymbols(document);
    }
};

function activate(context) {
    extensionContext = context;
    extensionPath = context.extensionPath;
    output = vscode.window.createOutputChannel('Walnut');
    diagnostics = vscode.languages.createDiagnosticCollection('walnut');

    context.subscriptions.push(
        output,
        diagnostics,
        tokensChanged,
        vscode.languages.registerDocumentSemanticTokensProvider(walnutSelector, provider, legend),
        vscode.languages.registerHoverProvider(walnutSelector, hoverProvider),
        vscode.languages.registerDefinitionProvider(walnutSelector, definitionProvider),
        vscode.languages.registerDeclarationProvider(walnutSelector, declarationProvider),
        vscode.languages.registerFoldingRangeProvider(walnutSelector, foldingProvider),
        vscode.languages.registerDocumentSymbolProvider(walnutSelector, symbolProvider, { label: 'Walnut' }),
        vscode.workspace.onDidCloseTextDocument(doc => { diagnostics.delete(doc.uri); lastResults.delete(doc.uri.toString()); errorLines.delete(doc.uri.toString()); hoverResults.delete(doc.uri.toString()); linkResults.delete(doc.uri.toString()); }),
        vscode.window.onDidChangeVisibleTextEditors(showErrorLines),
        vscode.window.onDidChangeVisibleTextEditors(showInactive),
        vscode.workspace.onDidSaveTextDocument(doc => {
            if (doc.uri.scheme !== 'file') return;
            const saved = path.resolve(doc.uri.fsPath);
            const isColors = watchedColorsFile && saved === path.resolve(watchedColorsFile);
            const isTheme = saved.toLowerCase().endsWith('.json') && themeFolders().some(f => path.dirname(saved) === path.resolve(f));
            if (isColors || isTheme) applyColors(true);
        }),
        vscode.workspace.onDidChangeConfiguration(e => {
            if (e.affectsConfiguration('walnut.colorsFile') || e.affectsConfiguration('walnut.colors.enabled') || e.affectsConfiguration('walnut.compilerPath') || e.affectsConfiguration('walnut.colorTheme')) { watchColors(); applyColors(true); }
            if (e.affectsConfiguration('walnut')) tokensChanged.fire();
        }),
        vscode.commands.registerCommand('walnut.editColors', editColors),
        vscode.commands.registerCommand('walnut.chooseColorsFile', chooseColorsFile),
        vscode.commands.registerCommand('walnut.removeColors', removeColors),
        vscode.commands.registerCommand('walnut.chooseCompiler', chooseCompiler),
        vscode.commands.registerCommand('walnut.refresh', () => { warnedMissingCompiler = false; tokensChanged.fire(); }),
        vscode.commands.registerCommand('walnut.nextOverload', (uri, line, col) => stepOverload(1, uri, line, col)),
        vscode.commands.registerCommand('walnut.previousOverload', (uri, line, col) => stepOverload(-1, uri, line, col)),
        vscode.commands.registerCommand('walnut.chooseColorTheme', chooseColorTheme),
        vscode.commands.registerCommand('walnut.saveColorsAsTheme', () => saveColorsAsTheme()),
        vscode.commands.registerCommand('walnut.openColorDesigner', openColorDesigner),
        { dispose: () => { if (watchedColorsFile) fs.unwatchFile(watchedColorsFile); for (const child of running.values()) child.kill(); if (errorLineDecoration) errorLineDecoration.dispose(); if (inactiveDecoration) inactiveDecoration.dispose(); } }
    );

    watchColors();
    applyColors(false);
}

function deactivate() {
}

module.exports = { activate, deactivate };
