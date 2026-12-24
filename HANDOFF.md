# HANDOFF – DR34MLESS (Stand 7.12.2026)

## Stand
- 2.0 (PR #32, VERSION 2.0.0 auf swtdr34mz' ausdrücklichen Wunsch): VCM (Menü VOICE > VCM + Phone, 0 = aus, im Preset),
  10 SIGNATURE-Presets vorn (alte Projekte behalten ihr Preset über das `bank`-Attribut), "?" neben PHONE mit
  "Section zoom", neue OTA-Filter (sättigende Integratoren, weiche Resonanz, 2x Oversampling), PHONE-LINK-Test im CI.
- Gemeinsamer Teil in swtd-common (`swtd_vcm.h`, `HelpButton::placeBesidePhone/placeCorner/onChange`) ist gemergt.

## MPC-Version (9.12.2026, PR #39, Entwurf)
- mpc/ wie bei ARIA: Wrapper `mpc/plugin/src/Dr34mlessMpc.cpp`, Seiten `mpc/skin/render_skin.cpp` (JUCE-Konsolenprogramm,
  nur neu rendern, wenn sich Seiten ändern), `make_skin.py` -> `mpc/plugin/skins/` (im Repo), Host-Test `mpc/test/`.
- Lokal: Host-Test 16/16, SDK-Validator --strict 0 Fehler. Auf echter MPC noch nicht getestet.
- Wartet auf swtdr34mz' OK zu den Seiten, dann PR auf "ready" stellen; danach Homepage-Karte (MPC-Sektion) und
  Open-MPC-Katalog-PR (mpc/catalog/dr34mless.json).

## Offen
- VCM-Regler sitzt nur im Menü (kein Platz im Panel ohne GUI-Umbau) – sichtbarer Knopf wäre in der Studio-Ansicht
  bei GLIDE / VOICES möglich, falls swtdr34mz das will.
- Beta-Automatik (Label "beta" -> echte Beta-Version, Post in #beta-builds per Webhook) – Wochenplan Di 8.12.

## Nächster Schritt
- Ab Mi 9.12.: VCM, "?"-Platz und SIGNATURE in die anderen Synths (Anleitung: swtd-common/README.md, Vorlage dieses
  Repo).
