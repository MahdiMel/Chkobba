"""Test UI : pilote un vrai Chromium comme un humain. Usage : python3 tests/ui_playwright.py [port] [dossier_captures]"""
import subprocess, sys, time, os
from playwright.sync_api import sync_playwright

PORT = sys.argv[1] if len(sys.argv) > 1 else "8098"
SHOTS = sys.argv[2] if len(sys.argv) > 2 else "/tmp/shots"
CHROME = next((os.path.join(r, "chrome") for r, _, f in os.walk("/opt/pw-browsers") if "chrome" in f and "chrome-linux" in r), None)
os.makedirs(SHOTS, exist_ok=True)
env = dict(os.environ, CHK_FAST="1")
server = subprocess.Popen(["./build/chkobba_server", "--port", PORT, "--web", "web", "--fill", "2"], env=env, stdout=subprocess.DEVNULL)
time.sleep(0.6)
errors, fails = [], 0

def check(ok, msg):
    global fails
    print(("  OK  " if ok else " FAIL ") + msg)
    fails += 0 if ok else 1

def watch(page, tag):
    page.on("pageerror", lambda e: errors.append(f"[{tag}] {e}"))
    page.on("console", lambda m: errors.append(f"[{tag}] console.{m.type}: {m.text}") if m.type == "error" else None)

def autoplay(page, until_selector, timeout=150, shot_at=None):
    """Joue en cliquant : coupe, carte, bouton d'action. S'arrete quand until_selector apparait."""
    return autoplay_many([page], until_selector, timeout, shot_at)[0]

def autoplay_many(pages, until_selector, timeout=150, shot_at=None):
    """Meme chose pour plusieurs pages, en alternance dans UN SEUL thread (l'API sync de Playwright n'est pas thread-safe)."""
    t0, taken, done = time.time(), set(), [False] * len(pages)
    while time.time() - t0 < timeout and not all(done):
        for i, page in enumerate(pages):
            if not done[i]:
                done[i] = _step(page, until_selector, shot_at, taken)
        time.sleep(0.03)
    return done

def _step(page, until_selector, shot_at, taken):
    if True:
        if page.locator(until_selector).count():
            return True
        try:
            if page.locator('[data-act="cutkeep"]').count():
                page.click('[data-act="cutkeep"]')
            elif page.locator('.actionbar [data-act="drop"], .actionbar [data-act="take"]').count():
                if shot_at and "action" not in taken:
                    page.screenshot(path=f"{SHOTS}/{shot_at}_action.png"); taken.add("action")
                page.locator('.actionbar [data-act="drop"], .actionbar [data-act="take"]').first.click()
            elif page.locator('.hand:not(.off) .card').count():
                cards = page.locator('.hand:not(.off) .card')
                cards.nth(0).click()
                if shot_at and "sel" not in taken:
                    page.screenshot(path=f"{SHOTS}/{shot_at}_selected.png"); taken.add("sel")
        except Exception:
            pass  # l'etat a change entre-temps : on reessaie
    return False

with sync_playwright() as p:
    br = p.chromium.launch(executable_path=CHROME, args=["--no-sandbox"])

    print("Accueil")
    ctx = br.new_context(viewport={"width": 1100, "height": 760})
    page = ctx.new_page(); watch(page, "desktop")
    page.goto(f"http://localhost:{PORT}/")
    page.wait_for_selector(".logo")
    check(page.locator('[data-act="quick"]').count() == 1 and page.locator('[data-act="practice"]').count() == 1, "boutons partie rapide / entrainement / table privee")
    time.sleep(0.4)
    check(page.locator("#online").inner_text().strip() == "1", "compteur de joueurs en ligne = 1")
    page.screenshot(path=f"{SHOTS}/01_home_fr.png")
    page.click('[data-act="lang"][data-v="ar"]'); page.screenshot(path=f"{SHOTS}/02_home_ar.png")
    check(page.evaluate("document.body.classList.contains('rtl')"), "arabe : mise en page droite-gauche")
    page.click('[data-act="lang"][data-v="en"]')
    check("Quick match" in page.inner_text("body"), "anglais : textes traduits")
    page.click('[data-act="rules"]'); page.screenshot(path=f"{SHOTS}/03_rules.png"); page.click('[data-act="close"]')
    page.click('[data-act="lang"][data-v="fr"]')

    print("Entrainement 2 joueurs, cible 11 : partie jouee a la souris")
    page.fill("#name", "Nour")
    page.click('[data-act="seg"][data-k="target"][data-v="11"]')
    page.click('[data-act="practice"]')
    page.wait_for_selector(".game")
    check(page.locator(".board.n2").count() == 1 and page.locator(".seat.top").count() == 1, "table a 2 joueurs affichee")
    ok = autoplay(page, ".sum", shot_at="04_game2")
    check(ok, "decompte de manche affiche")
    page.screenshot(path=f"{SHOTS}/05_round_summary.png")
    check(page.locator(".sum tr.tot").count() == 2, "tableau de decompte (total + score)")
    ok = autoplay(page, ".endtitle", timeout=200)
    check(ok, "ecran de fin de partie")
    page.screenshot(path=f"{SHOTS}/06_game_end.png")
    check(page.locator('[data-act="again"]').count() == 1, "bouton Rejouer present")
    page.click('[data-act="home"]'); page.wait_for_selector(".logo")
    check(True, "retour a l'accueil")

    print("Mobile, 4 joueurs")
    mctx = br.new_context(viewport={"width": 390, "height": 800}, device_scale_factor=2, is_mobile=True, has_touch=True)
    mp = mctx.new_page(); watch(mp, "mobile")
    mp.goto(f"http://localhost:{PORT}/"); mp.wait_for_selector(".logo")
    mp.screenshot(path=f"{SHOTS}/07_mobile_home.png")
    mp.click('[data-act="seg"][data-k="players"][data-v="4"]')
    mp.click('[data-act="practice"]')
    mp.wait_for_selector(".board.n4")
    check(mp.locator(".seat").count() == 3, "4 joueurs : 3 adversaires autour de la table")
    # on attend notre tour pour une capture realiste
    for _ in range(400):
        if mp.locator(".hand:not(.off) .card").count() and mp.locator(".tablecards .card").count(): break
        if mp.locator('[data-act="cutkeep"]').count(): mp.click('[data-act="cutkeep"]')
        time.sleep(0.05)
    mp.locator(".hand:not(.off) .card").first.tap()
    time.sleep(0.2)
    mp.screenshot(path=f"{SHOTS}/08_mobile_game4.png")
    sw = mp.evaluate("document.documentElement.scrollWidth <= window.innerWidth + 1")
    check(sw, "mobile : pas de defilement horizontal")
    mctx.close()

    print("Deux navigateurs, table privee en ligne")
    ca, cb = br.new_context(viewport={"width": 1000, "height": 720}), br.new_context(viewport={"width": 1000, "height": 720})
    A, B = ca.new_page(), cb.new_page(); watch(A, "A"); watch(B, "B")
    for pg, nm in ((A, "Amel"), (B, "Bilel")):
        pg.goto(f"http://localhost:{PORT}/"); pg.wait_for_selector(".logo"); pg.fill("#name", nm)
    A.click('[data-act="seg"][data-k="target"][data-v="11"]'); A.click('[data-act="create"]')
    A.wait_for_selector(".code")
    code = A.inner_text(".code").strip()
    check(len(code) == 4, f"code de table affiche : {code}")
    A.screenshot(path=f"{SHOTS}/09_wait_room.png")
    B.fill("#code", code.lower()); B.click('[data-act="join"]')
    A.wait_for_selector(".game"); B.wait_for_selector(".game")
    check(True, "les deux navigateurs sont en partie")
    # chat entre les deux
    A.click("#chatbtn"); A.fill("#chatin", "Bonne chance !"); A.press("#chatin", "Enter")
    B.wait_for_function("document.querySelector('#chatlog').innerText.includes('Bonne chance')")
    check(B.locator("#unread").is_visible(), "chat : message recu, pastille non-lu chez Bilel")
    # les deux jouent ; on ne s'arrete qu'a la fin
    res = autoplay_many([A, B], ".endtitle", timeout=220)
    check(all(res), "partie jouee jusqu'au bout par deux humains")
    wa, wb = A.inner_text(".endtitle"), B.inner_text(".endtitle")
    check(wa != wb, f"un vainqueur, un perdant ({wa.strip()} / {wb.strip()})")
    B.screenshot(path=f"{SHOTS}/10_online_end.png")
    br.close()

server.terminate()
real = [e for e in errors if "favicon" not in e]
check(not real, "aucune erreur JavaScript" + ("" if not real else " : " + " | ".join(real[:3])))
print(f"\n{fails} ECHEC(S)" if fails else "\nTous les tests UI passent.")
sys.exit(1 if fails else 0)
