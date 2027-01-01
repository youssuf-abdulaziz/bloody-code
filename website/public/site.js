// Everything here adds to a page that already works without it.
const all = (sel, from = document) => [...from.querySelectorAll(sel)];
const one = (sel) => document.querySelector(sel);
const calm = matchMedia('(prefers-reduced-motion: reduce)');
document.documentElement.classList.add('on');

// Tabs. Arrow keys move between them, as the pattern for tabs asks.
function tabs(group, first = 0) {
  const buttons = all('[role=tab]', group);
  const show = (at, focus) => {
    buttons.forEach((b, i) => {
      b.setAttribute('aria-selected', i === at);
      b.tabIndex = i === at ? 0 : -1;
      document.getElementById(b.getAttribute('aria-controls')).hidden = i !== at;
    });
    if (focus) buttons[at].focus();
    all('[data-bar]', document.getElementById(buttons[at].getAttribute('aria-controls'))).forEach(bar);
  };
  buttons.forEach((b, i) => {
    b.addEventListener('click', () => show(i));
    b.addEventListener('keydown', (e) => {
      const n = buttons.length;
      const to = { ArrowRight: (i + 1) % n, ArrowLeft: (i + n - 1) % n, Home: 0, End: n - 1 }[e.key];
      if (to === undefined) return;
      e.preventDefault();
      show(to, true);
    });
  });
  buttons.forEach((b) => { document.getElementById(b.getAttribute('aria-controls')).tabIndex = 0; });
  show(first);
}

// Bars, printed in dots: an ordered dither whose density falls and rises like uneven ink.
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
function bar(cell) {
  const [value, limit] = cell.dataset.bar.split('/').map(Number);
  const track = cell.firstChild ?? cell.appendChild(document.createElement('span'));
  const canvas = track.firstChild ?? track.appendChild(document.createElement('canvas'));
  const width = Math.round((track.clientWidth * value) / limit / 2);
  if (!width) return;
  canvas.width = width;
  canvas.height = 8;
  canvas.style.width = `${width * 2}px`;
  const ink = canvas.getContext('2d');
  const plain = 'plain' in cell.dataset;
  ink.fillStyle = plain ? '#343230' : '#5c0e1b';
  ink.fillRect(0, 0, width, 8);
  ink.fillStyle = plain ? '#85827c' : '#e8243f';
  for (let y = 0; y < 8; y++) {
    for (let x = 0; x < width; x++) {
      const density = 11.5 + 3 * Math.sin(x / 9 + y / 3) + 2 * Math.sin(x / 23 - y / 2);
      if (density > BAYER[(y % 4) * 4 + (x % 4)]) ink.fillRect(x, y, 1, 1);
    }
  }
  if (!calm.matches) canvas.animate([{ clipPath: 'inset(0 100% 0 0)' }, { clipPath: 'inset(0)' }], { duration: 600, easing: 'cubic-bezier(.16,1,.3,1)' });
}

// The download for the visitor's system comes first.
const system = navigator.userAgentData?.platform || navigator.platform || '';
const agent = navigator.userAgent;
const linux = /linux/i.test(system) && !/android/i.test(agent);
const note = /android|iphone|ipad/i.test(agent) ? 'Bloody Code runs on computers with Windows or Linux, not on a phone.'
  : /mac/i.test(system) ? 'there is no package for macOS yet. these are for Windows and Linux.' : '';
one('.mac').textContent = note;
one('.mac').hidden = !note;
all('[data-tabs]').forEach((g) => tabs(g, g.dataset.tabs === 'system' && linux ? (/fedora|arch|suse/i.test(agent) ? 2 : 1) : 0));
all('.versus [data-bar]').forEach(bar);
let wide = innerWidth;
addEventListener('resize', () => {
  if (innerWidth === wide) return;
  wide = innerWidth;
  all('[data-bar]').forEach(bar);
});

// Links and sizes follow the newest release. Without an answer they stay as written in the page.
async function newest() {
  const reply = await fetch('https://api.github.com/repos/youssuf-abdulaziz/bloody-code/releases/latest');
  if (!reply.ok) return;
  const { tag_name: tag, assets } = await reply.json();
  const find = (end) => assets.find((a) => a.name.endsWith(end));
  const ends = new Set(all('[data-asset]').map((a) => a.dataset.asset));
  if (![...ends].every(find)) return; // names changed: the links in the page still work
  all('[data-asset]').forEach((a) => { a.href = find(a.dataset.asset).browser_download_url; });
  all('[data-size]').forEach((s) => { s.textContent = `${(find(s.dataset.size).size / 1e6).toFixed(1)} MB`; });
  all('[data-name]').forEach((s) => { s.textContent = find(s.dataset.name).name; });
  all('[data-stem]').forEach((s) => { s.textContent = find(s.dataset.stem).name.replace('.tar.gz', ''); });
  all('[data-version]').forEach((s) => { s.textContent = tag.replace(/^v/, ''); });
}
newest().catch(() => {});

all('.copy').forEach((box) => {
  const button = document.createElement('button');
  button.type = 'button';
  button.textContent = 'copy';
  button.setAttribute('aria-live', 'polite');
  button.addEventListener('click', async () => {
    try {
      await navigator.clipboard.writeText(box.querySelector('code').textContent);
      button.textContent = 'copied';
    } catch {
      getSelection().selectAllChildren(box.querySelector('code'));
      button.textContent = 'selected';
    }
    setTimeout(() => { button.textContent = 'copy'; }, 1500);
  });
  box.append(button);
});

// The keyboard: [key, width], where a plain key is 4 wide and a row is 60.
const ROWS = [
  [['Esc', 6], ...[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12].map((n) => [`F${n}`, n > 6 ? 5 : 4])],
  ['`', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', ['Back', 8]],
  [['Tab', 6], ...'QWERTYUIOP[]', ['\\', 6]],
  [['Caps', 7], ..."ASDFGHJKL;'", ['Enter', 9]],
  [['Shift', 9], ...'ZXCVBNM,./', ['Shift ', 11]],
  [['Ctrl', 7], ['Win', 5], ['Alt', 6], ['Space', 24], ['Alt ', 6], ['Menu', 5], ['Ctrl ', 7]],
];
const board = one('.board');
const caps = new Map();
for (const row of ROWS) {
  for (const key of row) {
    const [name, size] = Array.isArray(key) ? key : [key, 4];
    const cap = document.createElement('span');
    cap.textContent = name.trim();
    cap.style.gridColumn = `span ${size}`;
    cap.setAttribute('aria-hidden', 'true');
    caps.set(name, cap);
    board.append(cap);
  }
}
const said = one('#said');
const choices = all('.list li').map((li) => {
  const button = document.createElement('button');
  button.type = 'button';
  button.append(...li.childNodes);
  li.append(button);
  const choice = { keys: li.dataset.keys.split(' '), button, text: li.textContent.trim().replace(/\s+/g, ' ') };
  button.addEventListener('click', () => press(choice));
  return choice;
});
const light = (keys) => caps.forEach((cap, name) => cap.classList.toggle('lit', keys.includes(name)));
function press(choice) {
  light(choice.keys);
  choices.forEach((c) => c.button.setAttribute('aria-pressed', c === choice));
  const name = choice.button.querySelector('kbd').textContent;
  said.textContent = `${name}: ${choice.button.querySelector('span').textContent}.`;
}
press(choices[0]);
const PLAIN = { Backquote: '`', Slash: '/', Comma: ',', BracketLeft: '[', BracketRight: ']', Space: 'Space' };
board.addEventListener('click', () => board.focus());
board.addEventListener('keydown', (e) => {
  if (e.key === 'Tab' || e.key === 'Escape') return;
  const main = PLAIN[e.code] ?? (/^F\d+$/.test(e.key) ? e.key : e.code.replace(/^(Key|Digit)/, ''));
  const held = [(e.ctrlKey || e.metaKey) && 'Ctrl', e.shiftKey && 'Shift', e.altKey && 'Alt'].filter(Boolean);
  const keys = /^(Control|Shift|Alt|Meta|OS)/.test(e.code) ? held : [...held, main];
  const choice = choices.find((c) => c.keys.join(' ') === keys.join(' '));
  if (choice) {
    e.preventDefault();
    press(choice);
  } else {
    light(keys);
    choices.forEach((c) => c.button.setAttribute('aria-pressed', false));
    said.textContent = keys.length > held.length ? 'not on this short list.' : '';
  }
});

// A model of the crash copies: made once a second, and brought back after the kill.
const draft = one('#draft');
const kill = one('#kill');
const fate = one('#fate');
const copied = one('#copied');
const gone = one('#gone');
let copy = draft.value;
let typed = draft.value;
copied.textContent = 'copied';
setInterval(() => {
  if (!gone.hidden || copy === draft.value) return;
  copy = draft.value;
  copied.textContent = 'copied';
}, 1000);
draft.addEventListener('input', () => {
  typed = draft.value;
  fate.textContent = '';
  copied.textContent = 'not copied yet';
});
kill.addEventListener('click', () => {
  if (gone.hidden) {
    gone.hidden = false;
    draft.disabled = true;
    draft.value = '';
    copied.textContent = '';
    fate.textContent = 'the app is gone.';
    kill.textContent = 'start it again';
    return;
  }
  gone.hidden = true;
  draft.disabled = false;
  draft.value = copy;
  copied.textContent = 'brought back';
  const lost = typed.length - copy.length;
  if (typed === copy) fate.textContent = 'back, with every character.';
  else if (!typed.startsWith(copy)) fate.textContent = 'back, without your last change.';
  else fate.textContent = `back, without the last ${lost === 1 ? 'character' : `${lost} characters`}.`;
  typed = copy;
  kill.textContent = 'kill the app';
});
