"""Test du lien d'invitation : un ami ouvre /?code=XXXX, tape son nom, rejoint la table. Usage : python3 tests/ui_invite.py [port]"""
import subprocess, sys, time, os
from playwright.sync_api import sync_playwright
PORT = sys.argv[1] if len(sys.argv) > 1 else "8089"
CHROME = next((os.path.join(r, "chrome") for r, _, f in os.walk("/opt/pw-browsers") if "chrome" in f and "chrome-linux" in r), None)
server = subprocess.Popen(["./build/chkobba_server", "--port", PORT, "--web", "web"], env=dict(os.environ, CHK_FAST="1"), stdout=subprocess.DEVNULL)
time.sleep(0.6); fails = 0
def check(ok, msg):
    global fails; print(("  OK  " if ok else " FAIL ") + msg); fails += 0 if ok else 1
errors = []
with sync_playwright() as p:
    br = p.chromium.launch(executable_path=CHROME, args=["--no-sandbox"])
    A = br.new_context(viewport={"width": 1000, "height": 720}).new_page()
    B = br.new_context(viewport={"width": 420, "height": 800}, is_mobile=True).new_page()
    for pg in (A, B):
        pg.on("dialog", lambda d: d.accept()); pg.on("pageerror", lambda e: errors.append(str(e)))
    A.goto(f"http://localhost:{PORT}/"); A.wait_for_selector(".logo"); A.fill("#name", "Hote")
    A.click('[data-act="seg"][data-k="target"][data-v="11"]'); A.click('[data-act="create"]'); A.wait_for_selector(".code")
    code = A.inner_text(".code").strip()
    check(A.locator('[data-act="copylink"]').count() == 1, f"salle d'attente : bouton 'copier le lien d'invitation' (table {code})")
    A.click('[data-act="copylink"]')  # ne doit pas planter (presse-papiers ou boite de dialogue de secours)
    B.goto(f"http://localhost:{PORT}/?code={code}"); B.wait_for_selector('[data-act="joininvite"]')
    check(code in B.inner_text("body") and B.locator("#name").count() == 1, "l'ami voit l'ecran d'invitation (code + champ nom), sans le menu complet")
    check(B.locator('[data-act="practice"]').count() == 0, "pas de menu complet pour l'invite")
    B.screenshot(path="/tmp/shots/11_invite_mobile.png")
    B.fill("#name", "Ami"); B.click('[data-act="joininvite"]')
    A.wait_for_selector(".game", timeout=15000); B.wait_for_selector(".game", timeout=15000)
    check(True, "l'hote et l'ami sont a la meme table en partie")
    names = B.inner_text("body")
    check("Hote" in names, "l'ami voit le nom de l'hote a table")
    # lien invalide
    C = br.new_context().new_page(); C.on("dialog", lambda d: d.accept())
    C.goto(f"http://localhost:{PORT}/?code=ZZZZ"); C.wait_for_selector('[data-act="joininvite"]'); C.click('[data-act="joininvite"]')
    C.wait_for_selector("#toast:not([hidden])")
    check("introuvable" in C.inner_text("#toast").lower() or "not found" in C.inner_text("#toast").lower(), "code d'invitation invalide : message clair")
    C.click('[data-act="skipinvite"]') if C.locator('[data-act="skipinvite"]').count() else None
    br.close()
server.terminate()
check(not errors, "aucune erreur JavaScript" + (": " + "; ".join(errors[:2]) if errors else ""))
print(f"\n{fails} ECHEC(S)" if fails else "\nTest du lien d'invitation : OK"); sys.exit(1 if fails else 0)
