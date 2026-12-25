# Projektregeln (dauerhaft, auch über Compactions hinweg)

- Bei jeder Arbeit an diesem Pebble-Projekt MUSS der Skill `pebble-watchface`
  (Skill-Ordner: pebble-watchface-agent-skill) geladen sein. Nach jeder
  Compaction/Kontextverlust sofort neu laden, bevor weitergearbeitet wird.
- Antworten und Kommentare: keine asiatischen Zeichen verwenden.
- Zielplattform: emery (Pebble Time 2, 200x228), SDK 4.44, Sprache C + PKJS.
- Inkrementell arbeiten; nach jeder Änderung: `pebble build`, Emulator-Test,
  Screenshot-Verifikation.