# Pedal Lab

Rispondi in italiano, con un linguaggio semplice e senza riassunti lunghi.

## Progetto

- App desktop (C++20 / JUCE 8.0.18 / NeuralAmpModelerCore) in `desktop/`: standalone + VST3 + `pedallab-render`.
- Il resto della cartella (`index.html`, `guida/`, `catture/`, `riferimenti/`, `strumenti/`) è la versione web e il materiale di supporto.
- Spec e piano: `docs/superpowers/specs/` e `docs/superpowers/plans/`. I piani 2026-12-07 e 2026-12-24 sono completi.
- Decisioni prese e problemi rinviati: `docs/registro-decisioni.md` (righe "Ruling:" e "minor (deferred)"). Leggi quello invece del piano intero, e aggiungi lì le nuove decisioni.

## Build e test

- `desktop/scripts/bt.sh [filtro-ctest]` (da Git Bash): build Release + test. CMake lo cerca nel PATH o nell'installazione WinGet.
- I log finiscono in `desktop/build/logs/`: cercaci dentro con grep, non leggerli interi.
- Requisiti e installer (Inno Setup, `desktop/installer/pedallab.iss`): vedi `desktop/README.md`.
- ASIO è sempre attivo e usa gli header inclusi in JUCE (GPLv3): lo SDK Steinberg non serve.

## Regole di lavoro

- Dopo ogni commit fai subito il push su GitHub, senza chiedere.
- Chiedi prima di forzare un push, riscrivere la cronologia o unire in `main`.
- Nei commit aggiungi la riga: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`
- Leggi i file a pezzi.
- Niente subagent, se l'utente non li chiede.
- Fermati e chiedi solo se serve scaricare qualcosa o se un test resta rosso dopo 2 tentativi.
