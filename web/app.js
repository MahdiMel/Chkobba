'use strict';
// ================================================================ utilitaires
const $ = (s) => document.querySelector(s);
const esc = (s) => String(s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const SUITS = ['♥', '♦', '♠', '♣'];
const FILL_SECONDS = 15;
const INVITE = (new URLSearchParams(location.search).get('code') || '').toUpperCase().replace(/[^A-Z]/g, '').slice(0, 4);

let lang = localStorage.getItem('chk_lang') || (navigator.language || 'fr').slice(0, 2);
if (!I18N[lang]) lang = 'fr';
const t = (k, ...a) => {
  let s = I18N[lang][k] ?? I18N.fr[k] ?? k;
  a.forEach((v, i) => { s = s.split('{' + i + '}').join(v); });
  return s;
};
const same = (a, b) => a && b && a.s === b.s && a.r === b.r;
const keyOf = (c) => c.s * 100 + c.r;

// ================================================================ cartes (HTML/CSS)
function rankLabel(r) { return I18N[lang].faces[r] || String(r); }
function cardEl(c, cls = '', attrs = '') {
  const face = c.r === 1 || c.r >= 8;
  const lbl = rankLabel(c.r);
  const val = c.r >= 8 ? `<i>${c.r}</i>` : '';
  const red = c.s < 2 ? 'red' : 'blk';
  const hay = c.s === 1 && c.r === 7 ? ' hayya' : '';
  const mid = face ? `${lbl}<small>${SUITS[c.s]}</small>` : SUITS[c.s];
  return `<div class="card ${red}${hay} ${cls}" data-k="${keyOf(c)}" ${attrs}>` +
    `<span class="tl">${lbl}${val}<b>${SUITS[c.s]}</b></span><span class="mid">${mid}</span>` +
    `<span class="br">${lbl}${val}<b>${SUITS[c.s]}</b></span></div>`;
}
const backEl = () => '<div class="card back"><span></span></div>';
const cardTxt = (c) => `<span style="color:${c.s < 2 ? '#ff6b6b' : '#fff'}">${esc(rankLabel(c.r))}${SUITS[c.s]}</span>`;
const cardsTxt = (cs) => cs.map(cardTxt).join(' + ');

// ================================================================ etat
const S = {
  ws: null, connected: false, name: localStorage.getItem('chk_name') || '', screen: 'home', online: 0,
  opt: { players: 2, target: 21, level: 3 }, table: null, waitSince: 0, game: null, last: null, chat: [], unread: 0, chatOpen: false,
};
window.__chk = S;  // pratique pour les tests

function newGame(m) {
  return {
    seat: m.seat, target: m.target, players: m.players, teams: m.teams, round: 0, dealer: 0,
    table: [], hand: [], counts: m.players.map(() => 0), deck: 0, turn: -1, myTurn: false, options: null, prevOptions: null,
    sel: null, deadline: 0, piles: [0, 0], chk: [0, 0], scores: [0, 0], log: [], lastMove: null, cut: null, ended: false,
  };
}
const teamOf = (g, seat) => g.teams.findIndex((tm) => tm.seats.includes(seat));
const optFor = (g, c) => (g.options || []).find((o) => same(o.card, c));

// ================================================================ reseau
function connect() {
  const proto = location.protocol === 'https:' ? 'wss' : 'ws';
  S.ws = new WebSocket(`${proto}://${location.host}/ws`);
  S.ws.onopen = () => { S.connected = true; $('#banner').hidden = true; send({ t: 'hello', name: S.name }); render(); };
  S.ws.onmessage = (e) => { let m; try { m = JSON.parse(e.data); } catch { return; } onMsg(m); };
  S.ws.onclose = () => {
    S.connected = false;
    const b = $('#banner');
    b.hidden = false;
    b.innerHTML = `${esc(t('disconnected'))} <button onclick="location.reload()">${esc(t('reload'))}</button>`;
  };
}
function send(o) { if (S.ws && S.ws.readyState === 1) S.ws.send(JSON.stringify(o)); }
setInterval(() => send({ t: 'ping' }), 25000);

function onMsg(m) {
  const g = S.game;
  switch (m.t) {
    case 'welcome': S.online = m.online; if (S.screen === 'home') updateOnline(); break;
    case 'online': S.online = m.n; updateOnline(); break;
    case 'error': toast(t('err_' + m.code)); if (m.code === 'illegal_move' && g && g.prevOptions) { g.options = g.prevOptions; g.myTurn = true; render(); } break;
    case 'table': S.table = m; S.waitSince = Date.now(); S.screen = 'wait'; render(); break;
    case 'game_start': S.game = newGame(m); S.screen = 'game'; S.table = null; closeModal(); S.chat = []; $('#chatlog').innerHTML = ''; render(); break;
    case 'round_start': g.round = m.round; g.dealer = m.dealer; g.piles = [0, 0]; g.chk = [0, 0]; g.lastMove = null; closeModal(); log(t('logRound', m.round)); render(); break;
    case 'cut': g.cut = m; g.lastMove = null; log(t('cutDraws', g.players[m.seat].name)); render(); break;
    case 'cut_ask': showCutModal(m.card); break;
    case 'cut_result': g.cut = null; closeModal(); log(t(m.keep ? 'cutKept' : 'cutLaid', g.players[m.seat].name)); render(); break;
    case 'void_deal': toast(t('voidDeal')); g.cut = null; break;
    case 'deal': g.table = m.table; g.hand = m.hand; g.counts = m.counts; g.deck = m.deck; g.cut = null; g.turn = -1; g.myTurn = false; g.sel = null; log(t('logDeal')); render(); break;
    case 'turn': g.turn = m.seat; if (m.seat !== g.seat) g.myTurn = false; g.deadline = m.timeout ? Date.now() + m.timeout * 1000 : 0; render(); break;
    case 'your_turn': g.options = m.options; g.myTurn = true; g.sel = null; g.deadline = Date.now() + m.timeout * 1000; render(); break;
    case 'move': onMove(m); break;
    case 'last_trick': { const tm = teamOf(g, g.seat); g.piles[m.team] += m.cards.length; g.table = []; log(t('lastTrick', g.teams[m.team].name)); render(); break; }
    case 'round_end': onRoundEnd(m); break;
    case 'game_end': g.ended = true; g.myTurn = false; showEndModal(m); break;
    case 'chat': addChat(m); break;
    case 'timeout': toast(t('timeout')); break;
    case 'afk': toast(t('afk')); break;
  }
}

function onMove(m) {
  const g = S.game;
  const name = g.players[m.seat].name;
  const tm = teamOf(g, m.seat);
  if (m.captured.length) g.piles[tm] += m.captured.length + 1;
  if (m.chkobba) { g.chk[tm] += 1; fx(t('chkobba')); }
  if (m.seat === g.seat) g.hand = g.hand.filter((c) => !same(c, m.card));
  g.table = m.table; g.counts = m.counts; g.sel = null;
  g.lastMove = { seat: m.seat, card: m.card, captured: m.captured, chkobba: m.chkobba, fresh: m.captured.length ? [] : [keyOf(m.card)] };
  log(m.captured.length ? `${t('logPlay', esc(name), cardTxt(m.card))} ${t('logTake', cardsTxt(m.captured))}` : t('logDrop', esc(name), cardTxt(m.card)), true);
  render();
}

function onRoundEnd(m) {
  const g = S.game;
  g.scores = m.teams.map((x) => x.score);
  g.myTurn = false;
  const me = teamOf(g, g.seat);
  const rows = [
    ['rCards', 'cards'], ['rDiamonds', 'diamonds'], ['rSevens', 'sevens'], ['rSixes', 'sixes'], null,
    ['karta', 'karta'], ['dineri', 'dineri'], ['bermila', 'bermila'], ['hayya', 'hayyaPt'], ['chkobbaPt', 'chkobbaPt'],
  ];
  let body = '';
  for (const r of rows) {
    body += r ? `<tr><td>${esc(t(r[0]))}</td>${m.teams.map((x, i) => `<td class="${i === me ? 'mine' : ''}">${x[r[1]]}</td>`).join('')}</tr>`
              : '<tr><td colspan="3" style="padding:2px"></td></tr>';
  }
  body += `<tr class="tot"><td>${esc(t('total'))}</td>${m.teams.map((x, i) => `<td class="${i === me ? 'mine' : ''}">+${x.total}</td>`).join('')}</tr>`;
  body += `<tr class="tot"><td>${esc(t('scoreRow'))} / ${g.target}</td>${m.teams.map((x, i) => `<td class="${i === me ? 'mine' : ''}">${x.score}</td>`).join('')}</tr>`;
  showModal(`<h2>${esc(t('summary'))}</h2><table class="sum"><tr><th></th>${m.teams.map((x, i) => `<th class="${i === me ? 'mine' : ''}">${esc(x.name)}${i === me ? ' ★' : ''}</th>`).join('')}</tr>${body}</table>` +
    `<div class="status" style="text-align:center" id="cd">${m.next ? esc(t('nextIn', m.next)) : esc(t('finalRound'))}</div>`);
  if (m.next) {
    let left = m.next;
    clearInterval(S.cdTimer);
    S.cdTimer = setInterval(() => { left--; const el = $('#cd'); if (!el || left < 0) clearInterval(S.cdTimer); else el.textContent = t('nextIn', left); }, 1000);
  }
  render();
}

// ================================================================ actions
function ensureHello() {
  const inp = $('#name');
  if (inp) S.name = inp.value.trim();
  localStorage.setItem('chk_name', S.name);
  send({ t: 'hello', name: S.name });
}
function doPlay(card, take) {
  const g = S.game;
  if (!g.myTurn) return;
  send({ t: 'play', card: { s: card.s, r: card.r }, take: take.map((c) => ({ s: c.s, r: c.r })) });
  g.prevOptions = g.options; g.options = null; g.myTurn = false; g.sel = null;
  render();
}
function goHome() { S.game = null; S.table = null; S.screen = 'home'; closeModal(); render(); }

document.addEventListener('click', (e) => {
  const el = e.target.closest('[data-act]');
  if (!el) return;
  const g = S.game;
  switch (el.dataset.act) {
    case 'lang': lang = el.dataset.v; localStorage.setItem('chk_lang', lang); ensureHelloSilent(); render(); break;
    case 'seg': ensureNameOnly(); S.opt[el.dataset.k] = Number(el.dataset.v); render(); break;
    case 'quick': ensureHello(); S.last = { t: 'quick', ...S.opt }; send({ t: 'quick', players: S.opt.players, target: S.opt.target }); break;
    case 'practice': ensureHello(); S.last = { t: 'practice', ...S.opt }; send({ t: 'practice', ...S.opt }); break;
    case 'create': ensureHello(); S.last = null; send({ t: 'create', ...S.opt }); break;
    case 'join': { ensureHello(); const code = ($('#code').value || '').trim().toUpperCase(); if (code) { S.last = null; send({ t: 'join', code }); } break; }
    case 'rules': showModal(`<h2>${esc(t('rules'))}</h2><pre>${esc(I18N[lang].rulesText)}</pre><button class="btn" data-act="close">${esc(t('close'))}</button>`); break;
    case 'close': closeModal(); break;
    case 'copy': copyText(S.table.code, 'copied'); break;
    case 'copylink': copyText(`${location.origin}/?code=${S.table.code}`, 'linkCopied'); break;
    case 'joininvite': ensureHello(); S.last = null; S.skipInvite = true; send({ t: 'join', code: INVITE }); break;
    case 'skipinvite': ensureNameOnly(); S.skipInvite = true; render(); break;
    case 'start': send({ t: 'start' }); break;
    case 'leave': if (S.screen === 'game' && !g.ended && !confirm(t('leaveAsk'))) break; send({ t: 'leave' }); goHome(); break;
    case 'home': send({ t: 'leave' }); goHome(); break;
    case 'again': if (S.last) { closeModal(); send(S.last); } else goHome(); break;
    case 'hand': { if (!g.myTurn) break; const c = g.hand[Number(el.dataset.i)]; g.sel = same(g.sel, c) ? null : c; render(); break; }
    case 'drop': doPlay(g.sel, []); break;
    case 'take': { const o = optFor(g, g.sel); doPlay(g.sel, o.captures[Number(el.dataset.k)]); break; }
    case 'cutkeep': send({ t: 'cut', keep: true }); closeModal(); break;
    case 'cutlay': send({ t: 'cut', keep: false }); closeModal(); break;
  }
});
document.addEventListener('dblclick', (e) => {
  const el = e.target.closest('[data-act="hand"]');
  const g = S.game;
  if (!el || !g || !g.myTurn) return;
  const c = g.hand[Number(el.dataset.i)];
  const o = optFor(g, c);
  if (o && o.captures.length <= 1) doPlay(c, o.captures[0] || []);
});
document.addEventListener('mouseover', (e) => {
  const el = e.target.closest('[data-act="take"]');
  const g = S.game;
  if (!g || !g.sel) return;
  const o = optFor(g, g.sel);
  const keys = el && o ? o.captures[Number(el.dataset.k)].map(keyOf) : [];
  document.querySelectorAll('.tablecards .card').forEach((c) => c.classList.toggle('pick', keys.includes(Number(c.dataset.k))));
});
function copyText(text, doneKey) {
  const ok = () => toast(t(doneKey));
  if (navigator.clipboard && window.isSecureContext) navigator.clipboard.writeText(text).then(ok).catch(() => prompt('', text));
  else prompt('', text);  // http://IP-locale n'est pas un contexte securise : copie manuelle
}
function ensureNameOnly() { const inp = $('#name'); if (inp) S.name = inp.value.trim(); }
function ensureHelloSilent() { ensureNameOnly(); }

// ================================================================ rendu
function render() {
  document.body.classList.toggle('rtl', lang === 'ar');
  document.documentElement.lang = lang;
  const chatOn = S.screen !== 'home';
  $('#chatbtn').hidden = !chatOn;
  if (!chatOn) $('#chat').hidden = true;
  if (!S.connected && !S.ws) return;
  if (S.screen === 'home') renderHome();
  else if (S.screen === 'wait') renderWait();
  else renderGame();
}

const seg = (k, vals, labelFn) => `<div class="seg">${vals.map((v) => `<button data-act="seg" data-k="${k}" data-v="${v}" class="${S.opt[k] === v ? 'on' : ''}">${esc(labelFn(v))}</button>`).join('')}</div>`;

function renderHome() {
  if (INVITE.length === 4 && !S.skipInvite) {  // un ami a clique sur un lien d'invitation : ecran minimal
    $('#app').innerHTML = `<div class="panel">
      <h1 class="logo">CHKOBBA</h1><p class="sub">${esc(t('subtitle'))}</p>
      <div class="langs">${Object.keys(I18N).map((l) => `<button data-act="lang" data-v="${l}" class="${l === lang ? 'on' : ''}">${esc(I18N[l].langName)}</button>`).join('')}</div>
      <div class="card-box"><div style="text-align:center;font-size:18px">${esc(t('invited', INVITE))}</div>
        <input id="name" maxlength="16" placeholder="${esc(t('namePh'))}" value="${esc(S.name)}" aria-label="${esc(t('name'))}"></div>
      <button class="btn primary" data-act="joininvite">▶ ${esc(t('joinInvite'))}</button>
      <button class="btn small" data-act="skipinvite">${esc(t('skipInvite'))}</button>
    </div>`;
    return;
  }
  $('#app').innerHTML = `<div class="panel">
    <h1 class="logo">CHKOBBA</h1><p class="sub">${esc(t('subtitle'))}</p>
    <div class="langs">${Object.keys(I18N).map((l) => `<button data-act="lang" data-v="${l}" class="${l === lang ? 'on' : ''}">${esc(I18N[l].langName)}</button>`).join('')}</div>
    <div class="card-box">
      <input id="name" maxlength="16" placeholder="${esc(t('namePh'))}" value="${esc(S.name)}" aria-label="${esc(t('name'))}">
      <div class="row"><span class="lbl">${esc(t('players'))}</span>${seg('players', [2, 4], (v) => t(v === 2 ? 'p2' : 'p4'))}</div>
      <div class="row"><span class="lbl">${esc(t('target'))}</span>${seg('target', [11, 21, 31], String)}</div>
      <div class="row"><span class="lbl">${esc(t('level'))}</span>${seg('level', [1, 2, 3, 4], (v) => t('l' + v))}</div>
    </div>
    <button class="btn primary" data-act="quick">⚡ ${esc(t('quick'))}</button>
    <div class="sub" style="font-size:12px;margin-top:-8px">${esc(t('quickD', FILL_SECONDS))}</div>
    <button class="btn" data-act="practice">🤖 ${esc(t('practice'))}</button>
    <button class="btn" data-act="create">➕ ${esc(t('create'))}</button>
    <div class="row"><input id="code" maxlength="4" placeholder="${esc(t('codePh'))}" style="flex:1;text-transform:uppercase;letter-spacing:4px;text-align:center"><button class="btn" data-act="join">${esc(t('join'))}</button></div>
    <button class="btn small" data-act="rules">📖 ${esc(t('rules'))}</button>
    <div class="online">🟢 <span id="online">${S.online}</span> ${esc(t('online'))}</div>
  </div>`;
}
function updateOnline() { const el = $('#online'); if (el) el.textContent = S.online; }

function renderWait() {
  const tb = S.table;
  const slots = [];
  for (let i = 0; i < tb.players; i++) slots.push(tb.names[i] ? `<div class="slot"><span>${esc(tb.names[i])}</span><span>${i === 0 ? '👑' : '✓'}</span></div>` : '<div class="slot empty"><span>…</span></div>');
  const left = Math.max(0, FILL_SECONDS - Math.floor((Date.now() - S.waitSince) / 1000));
  $('#app').innerHTML = `<div class="panel">
    <h1 class="logo" style="font-size:36px">CHKOBBA</h1>
    ${tb.public ? `<div class="card-box"><div><span class="spin"></span><span id="fill">${esc(t('searching', left))}</span></div></div>`
                : `<div class="card-box"><div class="lbl">${esc(t('tableCode'))}</div><div class="code">${esc(tb.code)}</div><div class="row"><button class="btn small" data-act="copy">📋 ${esc(t('copy'))}</button><button class="btn small primary" data-act="copylink">🔗 ${esc(t('copyLink'))}</button></div></div>`}
    <div class="slots">${slots.join('')}</div>
    <div class="sub">${tb.players} · ${tb.target} ${esc(t('pts'))}</div>
    ${tb.host ? `<button class="btn primary" data-act="start">▶ ${esc(t('start'))}</button><div class="sub" style="font-size:12px">${esc(t('startHint'))}</div>` : `<div class="sub"><span class="spin"></span>${esc(t('waiting'))}</div>`}
    <button class="btn danger" data-act="leave">${esc(t('leave'))}</button>
  </div>`;
}
setInterval(() => {
  if (S.screen === 'wait' && S.table && S.table.public) {
    const el = $('#fill');
    if (el) el.textContent = t('searching', Math.max(0, FILL_SECONDS - Math.floor((Date.now() - S.waitSince) / 1000)));
  }
  const g = S.game;
  const tm = $('#timer');
  if (tm && g && g.deadline && g.turn === g.seat) tm.textContent = Math.max(0, Math.ceil((g.deadline - Date.now()) / 1000));
}, 500);

function seatBox(g, s, pos) {
  const p = g.players[s];
  const mate = teamOf(g, s) === teamOf(g, g.seat);
  const n = g.counts[s] || 0;
  const backs = Array.from({ length: n }, backEl).join('');
  const tag = g.players.length === 4 && mate ? t('mate') : p.bot ? t('bot') : '';
  return `<div class="seat ${pos} ${g.turn === s ? 'active' : ''} ${mate ? 'mate' : ''}">
    <div class="avatar">${esc(p.name.slice(0, 1).toUpperCase())}</div>
    <div class="pname">${esc(p.name)} ${tag ? `<small>${esc(tag)}</small>` : ''}</div>
    <div class="fan">${backs}</div></div>`;
}

function renderGame() {
  const g = S.game, n = g.players.length, me = g.seat;
  const rel = (r) => (me + r) % n;
  const myT = teamOf(g, me), oppT = 1 - myT;
  const opt = g.sel && g.myTurn ? optFor(g, g.sel) : null;
  const capKeys = new Set(opt ? opt.captures.flat().map(keyOf) : []);
  const single = opt && opt.captures.length === 1;
  const fresh = new Set(g.lastMove ? g.lastMove.fresh : []);

  const tableHtml = g.table.length
    ? g.table.map((c) => cardEl(c, `${capKeys.has(keyOf(c)) ? (single ? 'pick' : 'cap') : ''} ${fresh.has(keyOf(c)) ? 'pop' : ''}`)).join('')
    : '';
  let lm = '';
  if (g.cut) lm = `<div class="lastmove"><b>${esc(g.players[g.cut.seat].name)}</b> ${esc(t('cutTitle'))} ${cardEl(g.cut.card)}</div>`;
  else if (g.lastMove) {
    const m = g.lastMove;
    lm = `<div class="lastmove"><b>${esc(g.players[m.seat].name)}</b> ${cardEl(m.card)}${m.captured.length ? ' → ' + m.captured.map((c) => cardEl(c)).join('') : ''}</div>`;
  } else lm = '<div class="lastmove" style="visibility:hidden">·</div>';

  let action = '';
  if (g.ended) action = '';
  else if (!g.myTurn) action = `<span class="status">${g.turn >= 0 && g.turn !== me ? esc(t('turnOf', g.players[g.turn].name)) : ''}</span>`;
  else if (!opt) action = `<span class="status">${esc(t('yourTurn'))} — ${esc(t('pickCard'))}</span>`;
  else if (!opt.captures.length) action = `<button class="btn primary" data-act="drop">${t('drop', cardTxt(g.sel))}</button>`;
  else action = opt.captures.map((cap, k) => `<button class="btn primary" data-act="take" data-k="${k}">${esc(t('take'))} ${cap.map((c) => cardEl(c, 'mini')).join('')}</button>`).join('');

  const hand = g.hand.map((c, i) => cardEl(c, same(c, g.sel) ? 'sel' : '', `data-act="hand" data-i="${i}"`)).join('');
  const sc = g.scores;
  const logHtml = g.log.slice(-3).map((l) => `<div>${l}</div>`).join('');

  $('#app').innerHTML = `<div class="game">
    <div class="topbar">
      <div class="score">${esc(t('we'))} <b>${sc[myT]}</b> – <b>${sc[oppT]}</b> ${esc(t('they'))}</div>
      <div class="meta">${esc(t('round'))} ${g.round} · ${esc(t('deck'))} ${g.deck}<br>
        <span style="font-size:11px">${esc(t('we'))}: ${g.piles[myT]} ${esc(t('cardsN'))}, ${g.chk[myT]} ${esc(t('chkN'))} · ${esc(t('they'))}: ${g.piles[oppT]}, ${g.chk[oppT]}</span></div>
      <button class="btn small danger" data-act="leave">✕</button>
    </div>
    <div class="board n${n}">
      ${seatBox(g, rel(n === 2 ? 1 : 2), 'top')}
      ${n === 4 ? seatBox(g, rel(3), 'left') : ''}
      <div class="center">${lm}<div class="tablecards">${tableHtml}</div></div>
      ${n === 4 ? seatBox(g, rel(1), 'right') : ''}
    </div>
    <div class="me ${g.turn === me ? 'active' : ''}">
      <div class="meinfo"><div class="avatar">${esc(g.players[me].name.slice(0, 1).toUpperCase())}</div><b>${esc(g.players[me].name)}</b>
        ${g.myTurn ? `<span class="timer" id="timer">${Math.max(0, Math.ceil((g.deadline - Date.now()) / 1000))}</span>` : ''}</div>
      <div class="actionbar">${action}</div>
      <div class="hand ${g.myTurn ? '' : 'off'}">${hand}</div>
    </div>
    <div class="log">${logHtml}</div>
  </div>`;
}

// ================================================================ fenetres, effets, chat
function showModal(html) { const o = $('#overlay'); o.innerHTML = `<div class="modal">${html}</div>`; o.hidden = false; }
function closeModal() { clearInterval(S.cdTimer); const o = $('#overlay'); o.hidden = true; o.innerHTML = ''; }
function showCutModal(card) {
  showModal(`<h2>${esc(t('cutTitle'))}</h2><div class="cutcard">${cardEl(card)}</div>
    <button class="btn primary" data-act="cutkeep">${esc(t('cutKeep'))}</button><button class="btn" data-act="cutlay">${esc(t('cutLay'))}</button>`);
}
function showEndModal(m) {
  const g = S.game, won = m.winner === teamOf(g, g.seat);
  showModal(`<div class="${won ? 'win' : ''}"><div class="endtitle">${won ? '🏆 ' : ''}${esc(t(won ? 'win' : 'lose'))}</div>
    <p style="text-align:center">${esc(t(won ? 'winD' : 'loseD'))}</p>
    <p style="text-align:center;font-size:22px;font-weight:800">${m.scores[teamOf(g, g.seat)]} – ${m.scores[1 - teamOf(g, g.seat)]}</p></div>
    ${S.last ? `<button class="btn primary" data-act="again">${esc(t('again'))}</button>` : ''}<button class="btn" data-act="home">${esc(t('home'))}</button>`);
}
function log(html, raw) { const g = S.game; g.log.push(raw ? html : esc(html)); if (g.log.length > 30) g.log.shift(); }
function toast(msg) {
  const el = $('#toast');
  el.textContent = msg; el.hidden = false;
  clearTimeout(S.toastT);
  S.toastT = setTimeout(() => { el.hidden = true; }, 3000);
}
function fx(text) {
  const el = $('#fx');
  el.hidden = true; void el.offsetWidth;  // relance l'animation
  el.textContent = text; el.hidden = false;
  clearTimeout(S.fxT);
  S.fxT = setTimeout(() => { el.hidden = true; }, 1400);
}
function addChat(m) {
  S.chat.push(m);
  const row = document.createElement('div');
  const b = document.createElement('b'); b.textContent = m.from + ': ';
  row.append(b, document.createTextNode(m.text));
  const box = $('#chatlog'); box.appendChild(row); box.scrollTop = box.scrollHeight;
  if (!S.chatOpen) { S.unread++; $('#unread').hidden = false; }
}
$('#chatbtn').addEventListener('click', () => {
  S.chatOpen = !S.chatOpen; $('#chat').hidden = !S.chatOpen;
  if (S.chatOpen) { S.unread = 0; $('#unread').hidden = true; $('#chatin').placeholder = t('chat'); $('#chatin').focus(); }
});
function sendChat() { const i = $('#chatin'); const v = i.value.trim(); if (v) send({ t: 'chat', text: v }); i.value = ''; }
$('#chatsend').addEventListener('click', sendChat);
$('#chatin').addEventListener('keydown', (e) => { if (e.key === 'Enter') sendChat(); });

connect();
render();
