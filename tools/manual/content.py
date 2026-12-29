CONTENT = {
"title": "CHORDER", "file": "Chorder", "repo": "Chorder",
"accent": "#ff7a2f", "accent2": "#4dd0e1",
"en": {
 "subtitle": "One key in, a whole chord out",
 "kind": "MIDI effect for macOS (Apple Silicon)  \xb7  VST3, Audio Unit and CLAP",
 "by": "by Dani Koenig",
 "intro": ("Chorder turns every key you play into a chord. Choose a chord type and it stays the same on every key, like the chord section of The One. "
           "If you want to stay in a key, switch KEY on and wrong notes move to the right place. "
           "Chorder makes no sound itself: put it before any synth."),
 "note": "Default: a fixed minor 7 on every key, the classic house and techno chord.",
 "blocks": [("Two versions", [
   ("Chorder", "MIDI effect. For Bitwig, Logic Pro (MIDI FX), Reaper, Cubase and other DAWs that accept MIDI effects."),
   ("Chorder Instrument", "Instrument with MIDI output, for Ableton Live. Makes no sound, it only sends MIDI to other tracks."),
 ])],
 "quick_title": "Quick start",
 "quick": [
   ("Bitwig, Reaper", "Put <b>Chorder</b> on an instrument track before the synth and play a key."),
   ("Logic Pro", "Instrument track: MIDI FX slot &gt; Audio Units &gt; Dani Koenig &gt; Chorder."),
   ("Ableton Live", "1. MIDI track 1: load <b>Chorder Instrument</b>.<br/>"
                    "2. MIDI track 2 with your synth: <i>MIDI From</i> = track 1, below that <i>Chorder Instrument</i>. Monitor = <i>In</i>.<br/>"
                    "3. Play a key on track 1 (or put a clip with notes on it). The chords play on your synth."),
 ],
 "first": "First patch: load Chorder before a stab or pad sound, leave it on MIN 7 and play single keys. Then try SPREAD on OPEN and BASS NOTE on -1 OCT.",
 "sections": [
  ("#ff7a2f", "CHORD", [
    ("Chord types", "18 types. Every key plays the chosen type. Change it while you hold a key and the chord changes with it; notes both chords share keep sounding."),
    ("CHORDS ON", "Off: your notes pass through unchanged."),
    ("PANIC / INIT", "PANIC silences all notes. INIT sets every control back to its default and clears the chord list."),
  ]),
  ("#1fb3c8", "KEY", [
    ("ON / OFF", "Off (default): the chord stays exactly as chosen. On: wrong notes move to the right place in the scale, notes that fit stay where they are."),
    ("Root and scale", "Two drop-downs: the root note, and major, minor, the modes, harmonic and melodic minor, pentatonics and blues."),
    ("Dots", "The notes of the scale. Click a dot to switch a note on or off and make your own scale (Custom). Right-click makes a note the root."),
  ]),
  ("#b388ff", "VOICING", [
    ("INVERSION", "Which chord note is at the bottom."),
    ("SPREAD", "CLOSED, OPEN, DROP 2 or WIDE: how far the notes are apart."),
    ("BASS NOTE", "Adds the root one or two octaves lower."),
    ("RND VELOCITY", "On (default): every note differs a little from the velocity you play. Left handle = how much softer, right handle = how much louder, e.g. -2 / +5. Off: all notes get the velocity you play."),
  ]),
  ("#e0a800", "PLAY", [
    ("CHORD", "All notes at once."),
    ("STRUM", "One note after the other. TIME sets the distance, DIRECTION is up, down or alternating."),
    ("ARP", "Arpeggio in DAW tempo with RATE, PATTERN, GATE and OCTAVES. With several keys held, the last one plays."),
  ]),
  ("#ff7a2f", "OUTPUT", [
    ("Chord list", "The last eight chords you played. The same chord twice in a row counts once. CLEAR empties the list."),
    ("CHORD / PROGRESSION", "Drag a field onto a track: it becomes a MIDI file with the last chord, or with the whole list. It uses the current strum or arp."),
    ("BARS PER CHORD", "Length of each chord in the MIDI file: 1/2, 1 or 2 bars."),
    ("Keyboard", "Orange = the key you play, turquoise = the notes that go to your synth. Click to play."),
  ]),
 ],
 "recipes": [
   ("Techno stab", "MIN 7 or MIN 9, KEY off, SPREAD CLOSED. Play two or three keys close together: the chord moves in parallel."),
   ("Clean progression", "KEY on, your root and Minor. Play any keys, every chord fits."),
   ("Wide pad", "MIN 9, SPREAD WIDE, BASS NOTE -1 OCT, STRUM with 40 ms."),
   ("Arp line", "ARP, 1/16, UP-DN, OCTAVES 2, GATE 40 %."),
 ],
 "tips": [
   "All settings are saved with the project and can be automated, including the chord type.",
   "Pitch bend, mod wheel and other controllers pass through to your synth.",
   "The synth must be polyphonic, otherwise you only hear one note of the chord.",
 ],
 "install": ("Download <b>Chorder-Installer.pkg</b> from github.com/danikoenig/Chorder/releases and double-click it. "
             "The installer puts Chorder and Chorder Instrument into the VST3, Components and CLAP folders. "
             "Restart the DAW and rescan the plugins. To remove everything, use Chorder-Uninstaller.pkg. "
             "Requirements: Apple Silicon Mac (M1 or newer), macOS 11 or newer."),
},
"de": {
 "subtitle": "Eine Taste rein, ein ganzer Akkord raus",
 "kind": "MIDI-Effekt für macOS (Apple Silicon)  \xb7  VST3, Audio Unit und CLAP",
 "by": "von Dani Koenig",
 "intro": ("Chorder macht aus jeder Taste einen Akkord. Du wählst einen Akkordtyp, und der bleibt auf jeder Taste gleich, wie im Chord-Bereich von The One. "
           "Willst du in einer Tonart bleiben, schaltest du KEY ein: Falsche Töne rutschen dann an den richtigen Ort. "
           "Chorder macht selbst keinen Ton: Leg ihn vor einen beliebigen Synth."),
 "note": "Grundstellung: ein fixer Moll-Septakkord auf jeder Taste, der klassische House- und Techno-Akkord.",
 "blocks": [("Zwei Versionen", [
   ("Chorder", "MIDI-Effekt. Für Bitwig, Logic Pro (MIDI-FX), Reaper, Cubase und andere DAWs mit MIDI-Effekten."),
   ("Chorder Instrument", "Instrument mit MIDI-Ausgang, für Ableton Live. Macht keinen Ton, schickt nur MIDI an andere Spuren."),
 ])],
 "quick_title": "Schnellstart",
 "quick": [
   ("Bitwig, Reaper", "<b>Chorder</b> auf einer Instrumentenspur vor den Synth legen und eine Taste spielen."),
   ("Logic Pro", "Instrumentenspur: MIDI-FX-Slot &gt; Audio Units &gt; Dani Koenig &gt; Chorder."),
   ("Ableton Live", "1. MIDI-Spur 1: <b>Chorder Instrument</b> laden.<br/>"
                    "2. MIDI-Spur 2 mit deinem Synth: <i>MIDI From</i> = Spur 1, darunter <i>Chorder Instrument</i>. Monitor = <i>In</i>.<br/>"
                    "3. Auf Spur 1 eine Taste spielen (oder einen Clip mit Noten anlegen). Die Akkorde spielen auf deinem Synth."),
 ],
 "first": "Erster Patch: Chorder vor einen Stab- oder Pad-Sound legen, auf MIN 7 lassen und einzelne Tasten spielen. Danach SPREAD auf OPEN und BASS NOTE auf -1 OCT probieren.",
 "sections": [
  ("#ff7a2f", "CHORD", [
    ("Akkordtypen", "18 Typen. Jede Taste spielt den gewählten Typ. Wechselst du ihn, während du eine Taste hältst, ändert sich der Akkord mit; gemeinsame Töne klingen weiter."),
    ("CHORDS ON", "Aus: Deine Noten laufen unverändert durch."),
    ("PANIC / INIT", "PANIC stoppt alle Noten. INIT setzt alles auf die Grundstellung und leert die Akkordliste."),
  ]),
  ("#1fb3c8", "KEY", [
    ("ON / OFF", "Aus (Grundstellung): Der Akkord bleibt genau wie gewählt. An: Falsche Töne rutschen an den richtigen Ort in der Skala, passende Töne bleiben, wo sie sind."),
    ("Grundton und Skala", "Zwei Auswahlmenüs: der Grundton sowie Dur, Moll, die Kirchentonarten, harmonisch und melodisch Moll, Pentatonik und Blues."),
    ("Punkte", "Die Töne der Skala. Ein Klick schaltet einen Ton ein oder aus, so machst du deine eigene Skala (Custom). Rechtsklick macht einen Ton zum Grundton."),
  ]),
  ("#b388ff", "VOICING", [
    ("INVERSION", "Welcher Akkordton zuunterst liegt."),
    ("SPREAD", "CLOSED, OPEN, DROP 2 oder WIDE: wie weit die Töne auseinanderliegen."),
    ("BASS NOTE", "Fügt den Grundton eine oder zwei Oktaven tiefer hinzu."),
    ("RND VELOCITY", "An (Grundstellung): Jeder Ton weicht leicht von deiner gespielten Velocity ab. Linker Griff = wie viel leiser, rechter Griff = wie viel lauter, z.B. -2 / +5. Aus: Alle Töne haben die gespielte Velocity."),
  ]),
  ("#e0a800", "PLAY", [
    ("CHORD", "Alle Töne gleichzeitig."),
    ("STRUM", "Ein Ton nach dem anderen. TIME ist der Abstand, DIRECTION die Richtung: hoch, runter oder abwechselnd."),
    ("ARP", "Arpeggio im DAW-Tempo mit RATE, PATTERN, GATE und OCTAVES. Bei mehreren gehaltenen Tasten spielt die letzte."),
  ]),
  ("#ff7a2f", "OUTPUT", [
    ("Akkordliste", "Die letzten acht gespielten Akkorde. Derselbe Akkord zweimal hintereinander zählt einmal. CLEAR leert die Liste."),
    ("CHORD / PROGRESSION", "Feld auf eine Spur ziehen: Daraus wird ein MIDI-File mit dem letzten Akkord oder der ganzen Liste, mit dem eingestellten Strum oder Arp."),
    ("BARS PER CHORD", "Länge jedes Akkords im MIDI-File: 1/2, 1 oder 2 Takte."),
    ("Tastatur", "Orange = deine Taste, türkis = die Töne, die an den Synth gehen. Mit der Maus spielbar."),
  ]),
 ],
 "recipes": [
   ("Techno-Stab", "MIN 7 oder MIN 9, KEY aus, SPREAD CLOSED. Zwei, drei nahe Tasten spielen: Der Akkord verschiebt sich parallel."),
   ("Saubere Akkordfolge", "KEY an, deinen Grundton und Minor wählen. Spiel beliebige Tasten, jeder Akkord passt."),
   ("Breites Pad", "MIN 9, SPREAD WIDE, BASS NOTE -1 OCT, STRUM mit 40 ms."),
   ("Arp-Linie", "ARP, 1/16, UP-DN, OCTAVES 2, GATE 40 %."),
 ],
 "tips": [
   "Alle Einstellungen werden mit dem Projekt gespeichert und lassen sich automatisieren, auch der Akkordtyp.",
   "Pitch Bend, Mod Wheel und andere Controller laufen zum Synth durch.",
   "Der Synth muss polyphon sein, sonst hörst du nur einen Ton des Akkords.",
 ],
 "install": ("Lade <b>Chorder-Installer.pkg</b> von github.com/danikoenig/Chorder/releases und doppelklicke es. "
             "Der Installer legt Chorder und Chorder Instrument in die Ordner VST3, Components und CLAP. "
             "DAW neu starten und Plugins neu scannen. Entfernen: Chorder-Uninstaller.pkg. "
             "Voraussetzungen: Mac mit Apple Silicon (M1 oder neuer), macOS 11 oder neuer."),
},
}
