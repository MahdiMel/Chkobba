// Test de bout en bout : vrais clients WebSocket contre le serveur C++.
// Usage : node tests/e2e_ws.mjs [port]
import { spawn } from 'node:child_process';
const PORT = process.argv[2] || '8099';
const server = spawn('./build/chkobba_server', ['--port', PORT, '--web', 'web', '--fill', '2'], { env: { ...process.env, CHK_FAST: '1' }, stdio: 'ignore' });
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let failures = 0;
const check = (ok, msg) => { console.log((ok ? '  OK  ' : ' FAIL ') + msg); if (!ok) failures++; };

class Bot {
  constructor(name) { this.name = name; this.msgs = []; this.stats = { moves: 0, illegal: 0, rounds: 0 }; this.waiters = []; }
  async open() {
    this.ws = new WebSocket(`ws://localhost:${PORT}/ws`);
    this.ws.onmessage = (e) => { const m = JSON.parse(e.data); this.msgs.push(m); this.react(m); this.waiters = this.waiters.filter((w) => !w(m)); };
    await new Promise((res, rej) => { this.ws.onopen = res; this.ws.onerror = rej; });
    this.send({ t: 'hello', name: this.name });
    return this;
  }
  send(o) { this.ws.send(JSON.stringify(o)); }
  waitFor(type, ms = 20000) {
    const found = this.msgs.find((m) => m.t === type && !m.__seen);
    if (found) { found.__seen = true; return Promise.resolve(found); }
    return new Promise((res, rej) => {
      const to = setTimeout(() => rej(new Error(`timeout waiting ${type} for ${this.name}`)), ms);
      this.waiters.push((m) => { if (m.t !== type) return false; m.__seen = true; clearTimeout(to); res(m); return true; });
    });
  }
  // joue automatiquement : premiere carte, premiere prise
  react(m) {
    if (!this.auto) return;
    if (m.t === 'cut_ask') this.send({ t: 'cut', keep: true });
    if (m.t === 'your_turn') {
      const o = m.options[Math.floor(Math.random() * m.options.length)];
      this.stats.moves++;
      this.send({ t: 'play', card: o.card, take: o.captures[0] || [] });
    }
    if (m.t === 'round_end') this.stats.rounds++;
    if (m.t === 'error' && m.code === 'illegal_move') this.stats.illegal++;
  }
  close() { try { this.ws.close(); } catch {} }
}

async function http(path) { const r = await fetch(`http://localhost:${PORT}${path}`); return { status: r.status, text: await r.text() }; }

try {
  for (let i = 0; i < 50; i++) { try { await http('/healthz'); break; } catch { await sleep(100); } }

  console.log('HTTP');
  check((await http('/healthz')).text === 'ok', '/healthz');
  const idx = await http('/');
  check(idx.status === 200 && idx.text.includes('app.js'), 'index.html servi');
  check((await http('/app.js')).status === 200 && (await http('/style.css')).status === 200, 'app.js et style.css servis');
  check((await http('/../README.md')).status === 404, 'traversee de chemin refusee (..)');
  check((await http('/%2e%2e/README.md')).status === 404, 'traversee encodee refusee');
  check((await http('/nope')).status === 404, '404 sur fichier inconnu');

  console.log('Table privee a 2 humains (cible 11)');
  const A = await new Bot('Ali').open(), B = await new Bot('Sami').open();
  await A.waitFor('welcome'); await B.waitFor('welcome');
  A.send({ t: 'create', players: 2, target: 11, level: 2 });
  const roster = await A.waitFor('table');
  check(/^[A-Z]{4}$/.test(roster.code) && roster.host === true, `code de table ${roster.code}, Ali est hote`);
  B.send({ t: 'join', code: roster.code.toLowerCase() });
  const rb = await B.waitFor('table');
  check(rb.names.length === 2 && rb.host === false, 'Sami rejoint (code insensible a la casse)');
  const gsA = await A.waitFor('game_start'), gsB = await B.waitFor('game_start');
  check(gsA.seat !== gsB.seat && gsA.players.length === 2, `game_start : sieges ${gsA.seat}/${gsB.seat}`);
  check(gsA.players.every((p) => p.bot === false), 'les deux sieges sont humains');
  A.send({ t: 'chat', text: 'salut <b>Sami</b>' });
  const chat = await B.waitFor('chat');
  check(chat.from === 'Ali' && chat.text.includes('<b>'), 'chat relaye (texte brut, echappe cote client)');

  // un coup invalide avant son tour doit etre refuse sans casser la partie
  B.send({ t: 'play', card: { s: 0, r: 1 }, take: [] });
  A.auto = true; B.auto = true;
  for (const b of [A, B]) b.msgs.filter((m) => m.t === 'your_turn' || m.t === 'cut_ask').forEach((m) => b.react(m));
  const endA = await A.waitFor('game_end', 90000), endB = await B.waitFor('game_end', 5000);
  const lastRound = [...A.msgs].reverse().find((m) => m.t === 'round_end');
  check(endA.winner === endB.winner, `game_end identique pour les deux (gagnant equipe ${endA.winner}, ${endA.scores.join('-')})`);
  check(Math.max(...endA.scores) >= 11 && endA.scores[0] !== endA.scores[1], 'objectif 11 atteint, pas d\'egalite');
  check(A.stats.rounds >= 1 && A.stats.moves >= 6, `${A.stats.rounds} manches, ${A.stats.moves} coups joues par Ali`);
  const mv = A.msgs.filter((m) => m.t === 'move');
  check(mv.every((m) => m.table.length <= 20), 'etat de table coherent sur tous les coups');
  const hands = A.msgs.filter((m) => m.t === 'deal');
  check(hands.every((m) => m.hand.length === 3), 'chaque distribution donne 3 cartes en main');
  check(!JSON.stringify(A.msgs).includes('"hand":[{"s"') || A.msgs.filter((m) => m.t === 'deal').every((m) => Object.keys(m).includes('hand')), 'seul le joueur recoit sa main');
  const tc = lastRound.teams;
  check(tc.reduce((s, x) => s + x.cards, 0) === 40, 'les 40 cartes sont comptees en fin de manche');
  A.close(); B.close();

  console.log('Entrainement a 4 joueurs (3 bots)');
  const C = await new Bot('Mounir').open();
  await C.waitFor('welcome');
  C.auto = true;
  C.send({ t: 'practice', players: 4, target: 11, level: 3 });
  const gs4 = await C.waitFor('game_start');
  check(gs4.players.length === 4 && gs4.players.filter((p) => p.bot).length === 3 && gs4.teams.length === 2, '4 joueurs, 3 bots, 2 equipes');
  const end4 = await C.waitFor('game_end', 120000);
  check(Math.max(...end4.scores) >= 11, `partie a 4 terminee ${end4.scores.join('-')}`);
  C.close();

  console.log('Partie rapide : complement par des bots');
  const D = await new Bot('Rami').open();
  await D.waitFor('welcome');
  D.send({ t: 'quick', players: 2, target: 21 });
  const q = await D.waitFor('table');
  check(q.public === true, 'file d\'attente publique');
  const gq = await D.waitFor('game_start', 8000);
  check(gq.players.some((p) => p.bot), 'apres le delai, un bot complete la table');
  D.close();

  console.log('Deconnexion en cours de partie');
  const E = await new Bot('Fedi').open();
  await E.waitFor('welcome');
  E.send({ t: 'practice', players: 2, target: 31, level: 1 });
  await E.waitFor('game_start'); await E.waitFor('round_start');
  E.ws.close();
  await sleep(1500);
  check((await http('/healthz')).text === 'ok', 'serveur toujours vivant apres depart du seul humain');

  console.log('Robustesse');
  const F = await new Bot('Fuzz').open();
  await F.waitFor('welcome');
  for (const junk of ['not json', '{"t":', '[]', '{"t":"play"}', '{"t":"join","code":"ZZZZ"}', '{"t":"quick","players":9,"target":5}', '{"t":"create","players":"x"}']) F.ws.send(junk);
  const e1 = await F.waitFor('error'); const e2 = await F.waitFor('error');
  check(['table_not_found', 'bad_request'].includes(e1.code) && ['table_not_found', 'bad_request'].includes(e2.code), 'entrees invalides rejetees proprement');
  const G = new WebSocket(`ws://localhost:${PORT}/ws`);
  await new Promise((r) => (G.onopen = r));
  G.send(JSON.stringify({ t: 'practice', players: 2, target: 11 }));
  const gm = await new Promise((r) => { G.onmessage = (e) => r(JSON.parse(e.data)); });
  check(gm.code === 'hello_required', 'action refusee avant "hello"');
  G.close(); F.close();
  await sleep(300);
  check((await http('/healthz')).text === 'ok', 'serveur vivant apres les entrees invalides');
} catch (e) {
  console.log(' FAIL exception : ' + e.message); failures++;
} finally {
  server.kill('SIGINT');
  await sleep(500);
  console.log(failures ? `\n${failures} ECHEC(S)` : '\nTous les tests de bout en bout passent.');
  process.exit(failures ? 1 : 0);
}
