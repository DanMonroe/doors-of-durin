"""Optional browser smoke test, run after build.py with Playwright and Chrome."""
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as p:
    browser = p.chromium.launch(channel="chrome")
    page = browser.new_page(viewport={"width": 700, "height": 850})
    errors = []
    page.on("pageerror", lambda exc: errors.append(str(exc)))
    page.goto(Path(__file__).with_name("Durin-Preview.html").resolve().as_uri())

    def click(label):
        page.get_by_role("button", name=label, exact=True).click()

    def shown(label):
        page.locator("#screen").get_by_text(label, exact=True).wait_for(timeout=2500)

    shown("Idle")
    click("Open")
    shown("Opening")
    page.wait_for_function("step >= 5")
    click("STOP")
    shown("STOP  /  Position unknown")
    assert page.locator("#screen").get_by_text("--", exact=True).count() == 2
    assert page.is_disabled("#open")
    click("Reset demo")
    click("Open")
    page.wait_for_function("step >= 5")
    if page.is_hidden("#tools"):
        click("Show maintenance")
    click("Drop link")
    frozen = page.evaluate("step")
    shown("Link lost")
    click("Reconnect")
    shown("Idle")
    page.wait_for_timeout(250)
    assert page.evaluate("step") == frozen
    click("Missing left angle")
    shown("Unavailable")
    click("Restore left angle")
    click("Close")
    shown("Closing")
    shown("Idle")
    click("Diagnostics")
    shown("Limit switches")
    click("Start isolated input test")
    shown("1234")
    shown("3072")
    assert page.is_disabled("#open") and page.is_disabled("#close")
    for label in ("Left closed", "Left open", "Right closed", "Right open"):
        click(label)
    page.wait_for_function("raw === 15 && stable !== 15")
    page.wait_for_function("stable === 15")
    assert page.get_by_text("HIGH / HIGH", exact=True).count() == 4
    click("Left encoder connected")
    shown("3072")
    assert page.get_by_text("1234", exact=True).count() == 0
    click("Right encoder connected")
    assert page.get_by_text("3072", exact=True).count() == 0
    click("Left open")
    click("STOP")
    shown("STOP  /  Position unknown")
    assert page.is_disabled("#test")
    click("Reset demo")
    click("Diagnostics")
    click("Start isolated input test")
    click("Left closed")
    if page.is_hidden("#tools"):
        click("Show maintenance")
    click("Drop link")
    shown("Link lost")
    click("Reconnect")
    assert page.get_by_text("Unavailable", exact=True).count() == 4
    click("Start isolated input test")
    assert page.get_by_text("LOW / LOW", exact=True).count() == 4
    click("Exit input test")
    click("Right tracking fault")
    shown("Fault  /  Right: Tracking")
    click("Speed")
    shown("Motion profiles")
    click("Effects")
    shown("Sound and lighting")
    click("Doors")
    shown("WEST GATE")
    click("Reset demo")
    click("Speed")

    def slider(name, value):
        page.locator("#"+name).evaluate("""(e, v) => {
          e.value=v; e.dispatchEvent(new Event('input'));
        }""", value)

    slider("opening", 200)
    slider("closing", 150)
    slider("rise", 0)
    slider("fall", 0)
    click("Right door")
    assert page.input_value("#opening") == "100"
    slider("rise", 2)
    slider("fall", 1)
    assert "3.0 / 4.0" in page.inner_text("#times")
    click("Effects")
    slider("volume", 34)
    slider("brightness", 40)
    page.select_option("#scene", label="Violet")
    assert page.inner_text("#sceneName") == "Violet"
    assert page.eval_on_selector("#strip", "e=>e.style.opacity") == "0.4"
    click("Open")
    assert page.eval_on_selector("#meter", "e=>e.value") == 34
    click("Mute")
    assert page.eval_on_selector("#meter", "e=>e.value") == 0
    click("Unmute")
    click("Speed")
    assert page.is_disabled("#opening")
    click("Doors")
    page.wait_for_function("step === 60 && rightStep < 60 && state === opening")
    click("STOP")
    assert page.inner_text("#sound") == "Silent"
    assert page.inner_text("#sceneName") == "Pause"
    click("Reset demo")
    click("Open")
    if page.is_hidden("#tools"):
        click("Show maintenance")
    click("Drop link")
    assert page.inner_text("#sound") == "Silent"
    assert page.inner_text("#sceneName") == "Off"
    click("Reconnect")
    assert page.inner_text("#sound") == "Silent"
    click("Right tracking fault")
    assert page.inner_text("#sceneName") == "Warning"
    assert not errors, errors
    browser.close()
    print("PASS offline desktop preview")
