# Test CTest di pedallab-render. Variabili: RENDER, WAVTOOL, MODEL (file .nam), WORK (cartella di lavoro).
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(expect_exit code)
  execute_process(COMMAND ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT rc EQUAL code)
    message(FATAL_ERROR "atteso codice ${code}, ottenuto ${rc}: ${ARGN}\n${out}${err}")
  endif()
  set(last_out "${out}" PARENT_SCOPE)
  set(last_err "${err}" PARENT_SCOPE)
endfunction()

expect_exit(0 "${WAVTOOL}" make-di "${WORK}/di_riff.wav")
file(WRITE "${WORK}/preset.json"
  "{\"format\":\"pedal-lab-desktop-preset\",\"version\":1,\"name\":\"render\",\"params\":{\"ir_on\":0,\"rvb_on\":1},\"nam\":{\"path\":\"${MODEL}\"},\"ir\":{\"path\":\"\"}}")

# Caso principale: render con il modello di esempio.
expect_exit(0 "${RENDER}" "${WORK}/di_riff.wav" "${WORK}/preset.json" "${WORK}/output.wav")
if(NOT EXISTS "${WORK}/output.wav")
  message(FATAL_ERROR "output.wav non creato")
endif()
expect_exit(0 "${WAVTOOL}" info "${WORK}/output.wav")
if(NOT last_out MATCHES "channels=2 samples=480000 rate=48000 bits=24")
  message(FATAL_ERROR "uscita inattesa: ${last_out}")
endif()

# Codici di errore.
expect_exit(2 "${RENDER}" "${WORK}/di_riff.wav")
expect_exit(3 "${RENDER}" "${WORK}/non_esiste.wav" "${WORK}/preset.json" "${WORK}/x.wav")
file(WRITE "${WORK}/altro.json" "{\"format\":\"altro\"}")
expect_exit(4 "${RENDER}" "${WORK}/di_riff.wav" "${WORK}/altro.json" "${WORK}/x.wav")

# File mancante: avviso su stderr, render comunque riuscito.
file(WRITE "${WORK}/manca.json"
  "{\"format\":\"pedal-lab-desktop-preset\",\"version\":1,\"name\":\"m\",\"params\":{},\"nam\":{\"path\":\"${WORK}/sparito.nam\"},\"ir\":{\"path\":\"\"}}")
expect_exit(0 "${RENDER}" "${WORK}/di_riff.wav" "${WORK}/manca.json" "${WORK}/y.wav")
if(NOT last_err MATCHES "sparito.nam")
  message(FATAL_ERROR "manca l'avviso sul file non trovato: ${last_err}")
endif()

# Griglia v2 con due percorsi: funziona. Senza percorso verso l'uscita: file muto e avviso.
set(blocks "\"blocks\":[{\"id\":1,\"type\":\"eq\",\"row\":0,\"col\":0},{\"id\":2,\"type\":\"dly\",\"row\":1,\"col\":0}]")
file(WRITE "${WORK}/grid.json" "{\"format\":\"pedal-lab-desktop-preset\",\"version\":2,\"name\":\"g\",\"mode\":\"grid\",${blocks},\"links\":[{\"from\":\"in\",\"to\":1},{\"from\":\"in\",\"to\":2},{\"from\":1,\"to\":\"out\"},{\"from\":2,\"to\":\"out\"}]}")
expect_exit(0 "${RENDER}" "${WORK}/di_riff.wav" "${WORK}/grid.json" "${WORK}/grid.wav")
if(NOT last_err STREQUAL "")
  message(FATAL_ERROR "avvisi inattesi: ${last_err}")
endif()
file(WRITE "${WORK}/muto.json" "{\"format\":\"pedal-lab-desktop-preset\",\"version\":2,\"name\":\"m\",\"mode\":\"grid\",${blocks},\"links\":[]}")
expect_exit(0 "${RENDER}" "${WORK}/di_riff.wav" "${WORK}/muto.json" "${WORK}/muto.wav")
if(NOT last_err MATCHES "nessun percorso")
  message(FATAL_ERROR "manca l'avviso sul percorso: ${last_err}")
endif()
