# Roadmap: MilkyCat (Modernisierung der MilkyTracker-Oberfläche)

## Zielbild

MilkyCat (*Classic tracking. Modern feeling.*) ist ein moderner Fork von
MilkyTracker mit einer dunklen, auf Retina-Displays gut lesbaren Oberfläche auf
Basis von Catppuccin Mocha (zukünftige Schriften: Geist und JetBrains Mono).
Die Modernisierung nutzt zunächst die vorhandene UI-Architektur und bewahrt
Tracker-Workflow, Audioverhalten, Dateiformate und Apple-Silicon-Unterstützung.

## Technischer Ausgangspunkt

Die Oberfläche ist kein Satz nativer AppKit-Controls. `src/ppui/` zeichnet ein
eigenes, pixelbasiertes UI in einen Bildpuffer. `src/tracker/` setzt daraus den
Tracker mit weitgehend festen Pixelpositionen zusammen. Unter macOS überträgt
die Cocoa-Schicht diesen Puffer als OpenGL-Textur in ein `NSOpenGLView`.

Die wichtigsten Einstiegspunkte sind:

| Bereich | Zentrale Dateien | Bedeutung |
| --- | --- | --- |
| Farben | `src/tracker/TrackerConfig.cpp`, `src/tracker/GlobalColorConfig.*`, `src/ppui/PPUIConfig.*` | Standardfarben, semantische Zuordnung und Control-Farben |
| Farbprofile | `src/tracker/ColorPaletteContainer.*`, `src/tracker/ColorExportImport.*`, `src/tracker/TrackerSettings.cpp`, `src/tracker/SectionSettings.cpp` | Speichern, Laden, Import und Einstellungsoberfläche |
| Schriften | `src/ppui/Font.*`, `resources/fonts/` | Eingebettete Bitmap-Fonts mit festen Zeichengrößen |
| Rendering | `src/ppui/GraphicsAbstract.h`, `src/ppui/Graphics_BGR24.cpp`, `src/ppui/Screen.*` | Zeichen-API, Bildpuffer und Paint-Ablauf |
| macOS-Ausgabe | `src/ppui/cocoa/DisplayDevice_COCOA.*`, `src/tracker/cocoa/MTTrackerView.*` | Übergabe des Bildpuffers und Retina-fähige OpenGL-Ausgabe |
| Controls | `src/ppui/Button.*`, `src/ppui/ListBox.*`, `src/ppui/ScrollBar.h`, `src/ppui/Scrollbar.cpp`, `src/ppui/Slider.*`, `src/ppui/Menu.*`, `src/ppui/Container.*` | Gemeinsame Bedienelemente und deren Darstellung |
| Hauptlayout | `src/tracker/TrackerInit.cpp`, `src/tracker/Tracker.h`, `src/tracker/Section*.cpp` | Aufbau der Hauptansicht und fester Teilbereiche |
| Tracker | `src/tracker/PatternEditorControl.*`, `src/tracker/PatternEditor.*`, `src/tracker/ScopesControl.*` | Pattern-Darstellung, Cursor, Spalten und Scopes |
| Samples | `src/tracker/SampleEditorControl.*`, `src/tracker/SampleEditor.*` | Wellenform, Auswahl, Marker und Sample-Bedienung |

## Nicht Teil dieser Roadmap

- Änderungen an Audio-Engine, Mixer oder Wiedergabealgorithmen.
- Änderungen an Modulformaten oder deren Kompatibilität.
- Eine vollständige Neuentwicklung mit einem neuen UI-Framework.
- Neue Abhängigkeiten ohne nachgewiesenen Bedarf und ausdrückliche Zustimmung.
- Eine grundlegende Änderung des klassischen Tracker-Workflows.

## Phase 0: Referenzzustand sichern

### Arbeiten

- Reproduzierbaren macOS-Build und Startvorgang dokumentieren.
- Vergleichsbilder der Hauptansicht, Einstellungen, Pattern- und Sample-Editoren
  bei einfacher und zweifacher Skalierung erstellen.
- Kernabläufe prüfen: Modul öffnen, abspielen, bearbeiten und speichern.
- Aktuelle Fenstergrößen, Skalierung und bekannte Darstellungsfehler notieren.

### Fertig, wenn

- Build und Start auf Apple Silicon reproduzierbar sind.
- Vergleichsbilder und eine kurze manuelle Prüfliste vorliegen.
- Der Ausgangszustand ohne Produktionscode-Änderung dokumentiert ist.

## Phase 1: Catppuccin-Mocha-Farbprofil

### Arbeiten

- Vorhandene Farbrollen den Catppuccin-Mocha-Farben zuordnen.
- Zuerst ein neues vordefiniertes Farbprofil ergänzen; Nutzerprofile und
  Import/Export beibehalten.
- Kontrast für Text, Auswahl, Cursor, Aufnahme und Warnungen prüfen.
- Verbleibende hart codierte UI-Farben inventarisieren und schrittweise an
  semantische Rollen anbinden.

### Fertig, wenn

- Das Profil in den bestehenden Einstellungen auswählbar und persistent ist.
- Hauptansicht, Pattern-Editor, Listen und Sample-Wellenform lesbar sind.
- Ein vorhandenes Profil jederzeit als Rückweg gewählt werden kann.

## Phase 2: Gemeinsame Controls modernisieren

### Status

Abgeschlossen: Der Flat-Modus ist für neue Konfigurationen Standard, bestehende
Nutzerprofile bleiben erhalten. Gemeinsame Controls (Buttons, Checkboxen,
Radiobuttons, Slider, Scrollbars, Listen, Panels, Dialoge und Menüs) wurden
innerhalb der PPUI-Architektur vereinheitlicht, der Pattern-Hintergrund nutzt
Catppuccin Mocha (`#11111B`, rückwärtskompatibel für 43-Farben-Profile).
Die manuelle Sichtprüfung und der Build waren erfolgreich.

## Branding-Übergang: MilkyCat

### Status

Umgesetzt für macOS: Sichtbarer Anwendungsname, Fenstertitel, About-Dialog,
App-Bundle (`MilkyCat.app`) und eigenständiger Bundle-Identifier
(`org.milkycat.MilkyCat`) unter Erhalt aller MilkyTracker-Urheberrechte und der
GPL. Konfigurations- und temporäre Pfade sind vollständig von MilkyTracker
getrennt (`$XDG_CONFIG_HOME/milkycat/config` bzw. `~/.config/milkycat/config`
und `~/.milkycat_temp`), sodass bestehende MilkyTracker-Konfigurationen
unberührt bleiben und Neuinstallationen mit den MilkyCat-Standardwerten starten.

Das macOS-Bundle verwendet das vorhandene WaveCat-App-Icon aus
`branding/MilkyCat.icns`. CMake übernimmt es nach `Contents/Resources`
und setzt `CFBundleIconFile` auf `MilkyCat.icns`. Die Dateityp-Icons
behalten ihre bisherigen Zuordnungen.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Die Bundle-Datei ist bytegleich mit der Branding-Vorlage und die
generierte Info.plist ist gültig. An einem frischen Bundle-Pfad zeigte
macOS WaveCat als Finder-Dateiicon und als Icon der laufenden App.
Am bereits registrierten Build-Pfad lieferte macOS beim ersten Test
noch das alte Icon aus dem Cache. Dock und App-Switcher wurden
nicht separat visuell geprüft.

### Arbeiten

- Buttons, Checkboxen, Radiobuttons, Slider, Scrollbars, Menüs und Listen
  nacheinander vereinheitlichen.
- Starke 3D-Verläufe und Rahmen durch klare Flächen und Zustände ersetzen.
- Fokus-, Aktiv-, Gedrückt- und Deaktiviert-Zustände konsistent darstellen.
- Kleine Symbolersetzungen zunächst mit vorhandenen Zeichenmitteln umsetzen.

### Fertig, wenn

- Jeder Zustand mit Maus und Tastatur eindeutig erkennbar ist.
- Dialoge und Hauptansicht dieselbe visuelle Sprache verwenden.
- Aktionen, Trefferflächen und Tastenkürzel unverändert funktionieren.

## Phase 3: Typografie und Retina-Strategie

### Zielschriften & Lizenzierung

- **Pattern-Editor, Zahlen, Parameter:** JetBrains Mono Regular (Monospace)
- **Allgemeine UI-Texte:** Geist Regular
- **Buttons und Menüs:** Geist Medium
- **Überschriften:** Geist Semibold
- Alle Schriften werden lokal unter `resources/fonts/` mitgeliefert (keine
  Laufzeit-Netzwerkabhängigkeit). Beide Schriftfamilien stehen unter der
  GPL-kompatiblen **SIL Open Font License 1.1 (OFL-1.1)**; deren Lizenztexte
  und Urheberrechtshinweise werden vollständig beigefügt.

### Technische Ausgangslage & Analyse

- **Bitmap-System (`src/ppui/Font.*`, `src/ppui/Graphics_*.cpp`):** `PPFont`
  verwendet 1-Bit-Monochrom-Bitmaps (`Bitstream`) mit festen Zeichenbreiten
  (`FONT_TINY` 6x5, `FONT_SYSTEM` 8x8, `FONT_LARGE`, `FONT_HUGE`) und
  Tracker-Sonderzeichen (`0xEF`, `0xFD`, `0xFE`, `0xFF`). `PPGraphics` kennt
  bisher kein Alpha-Blending für geglättete Glyphen.
- **Metriken & Hit-Testing:** `PatternEditorControl` berechnet Spaltenbreiten
  (`slotSize`), Cursorpositionen (`cursorPositions`) und Maus-Trefferflächen
  direkt über `font->getCharWidth()`. Auch viele UI-Controls nutzen feste
  Pixelhöhen (z. B. 9-11 px) und `getStrWidth()`.
- **FreeType vs. CoreText:** Natives macOS-CoreText ist plattformgebunden und
  würde Linux/Windows/Haiku ausschließen. **FreeType** ist plattformübergreifend,
  wartbar und liefert konsistente Metriken sowie 8-Bit-Alpha-Glyphen (Hinweis:
  Aufnahme als Abhängigkeit erfordert zu gegebener Zeit ausdrückliche Freigabe).
- **Retina & Performance:** Da `DisplayDevice_COCOA` den Software-Puffer per
  OpenGL-Textur skaliert, werden Vektorschriften über einen **vorgerenderten
  Glyph-Atlas** (Cache pro Font-Rolle, Größe und `scaleFactor`) mit
  Alpha-Blending gerastert, um scharfe Retina-Darstellung bei minimaler CPU-Last
  zu erreichen.

### Schrittweise Migration & Rückfallmöglichkeit

1. **Rendering-Basis (Phase 4.1):** Schriftrollen, Rasterung, Glyph-Cache und
   Bitmap-Fallback bereitstellen. Der Status steht im folgenden Abschnitt.
2. **Pattern-Editor zuerst:** `JetBrains Mono Regular` für `PatternMono`
   anbinden (feste Zellbreite kompatibel zu `slotSize` und Hit-Testing;
   Bitmap-Fallback für UI-Sonderzeichen).
3. **UI-Proportionalschrift:** `getStrWidth()` / `shrinkString()` auf echte
   Glyph-Advances umstellen und `Geist` schrittweise in abgegrenzten Bereichen
   (Menüs, Einstellungen, Überschriften) erproben.
4. **Rückfallmöglichkeit:** Über einen Konfigurationsschalter bleiben die
   ursprünglichen Bitmap-Fonts (`PPFont`) jederzeit aktivierbar.

### Fertig, wenn

- Texte bei einfacher und zweifacher Skalierung scharf und lesbar sind.
- Tracker-Spalten exakt ausgerichtet bleiben.
- Beschriftungen, Mauskoordinaten und Trefferflächen nicht verrutschen.

## Phase 4: Layout und visuelle Hierarchie

### Phase 4.1 · Technische Schriftbasis

- CMake bindet FreeType über `Freetype::Freetype` ein. Der native macOS-Build
  verwendet die lokal installierte FreeType-Bibliothek.
- `MilkyCat.app/Contents/Resources/fonts` enthält JetBrains Mono Regular,
  Geist Regular, Medium und Semibold sowie beide OFL-1.1-Lizenzdateien.
- Die Rollen `PatternMono`, `UiRegular`, `UiMedium` und `UiSemibold`
  laden die zugehörigen Schriften. Der Cache speichert die gerasterten Glyphen
  nach Rolle, Schriftgröße, Skalierungsfaktor und Zeichen. PPUI mischt die
  8-Bit-Deckkraft mit den vorhandenen Bildpunkten.
- Bei fehlenden Schriften oder Glyphen und für Tracker-Sonderzeichen greift
  der Bitmap-Fallback. Die vorhandenen Controls und Editoren zeichnen
  weiterhin mit ihren bisherigen Bitmap-Schriften.
- Der native arm64-Build und ein separater Laufzeittest für Bundle-Auflösung,
  Rollen, Cache, Alpha-Blending und Bitmap-Fallback bei 1× und 2× waren
  erfolgreich. MilkyCat startete. Der Zugriff auf das App-Fenster lief im
  Prüfwerkzeug in ein Timeout. Die Sichtprüfung der Vektorschriften und der
  festen Pattern-Spalten folgt bei der jeweiligen Umstellung.

### Phase 4.2 · JetBrains Mono im Pattern-Editor

- `PatternMono` zeichnet Noten, Instrumente, Lautstärkewerte, Effekte und
  Zeilennummern standardmäßig mit JetBrains Mono Regular. Die gewählte
  Schriftgröße bestimmt weiterhin Zellbreite und Zeilenhöhe. Alle
  Vektorglyphen einer Schriftgröße verwenden dieselbe Grundlinie. Cursor,
  Spalten, Auswahl, Mauskoordinaten und Catppuccin-Farbzuordnung verwenden
  die bisherigen Berechnungen.
- Unter **Config → Fonts → Pattern Editor → JetBrains Mono** lässt sich
  auf die klassische Bitmap-Darstellung zurückschalten. Gespeichert wird
  die Einstellung als `PATTERNMONO`. Tracker-Sonderzeichen wie Note-Off,
  Lautstärkesymbole und Leerstellenpunkte verwenden die Bitmap-Darstellung
  auch bei aktivierter Option.
- Geprüft auf macOS arm64 mit einem Release-Build und isolierten
  Konfigurationen für 1× und 2×. Die App zeigte das Pattern in beiden
  Konfigurationen. Der Sichtvergleich umfasste Zeilenausrichtung und den
  Wechsel zurück zur Bitmap-Schrift. Beide Konfigurationsdateien enthielten
  die erwarteten Werte für Skalierung und Schriftoption.
- Softwarepuffer-Test mit beiden Skalierungsfaktoren und den vier
  vorhandenen Zellgrößen. Vertikale Glyphengrenzen, Bitmap-Sonderzeichen und
  Wiederverwendung derselben Glyphenmasken geprüft. Noteneingabe,
  Tastaturnavigation, Mausauswahl, Cursorpositionen und Scrollen in beiden
  Richtungen über Editor-Ereignisse geprüft. Mausauswahl sowie vertikales
  Scrollen waren auch im App-Fenster sichtbar.
- `theday.xm` geladen, über den vorhandenen Mixer zu PCM abgespielt,
  als separate XM-Testdatei gespeichert und erneut geladen. Die Wiedergabe
  lief auch im App-Fenster, erkennbar an Scopes und laufender Pattern-Zeile.
- CPU-Messung mit warmem Cache im arm64-Release-Build, 400 × 180 Pixel
  großer Editor-Ausschnitt, sieben Durchläufe zu je 500 Paints pro Modus.
  Median und Spanne pro Paint lagen bei 55,1 µs (54,9–56,7 µs) mit JetBrains
  Mono und 49,5 µs (49,0–58,9 µs) mit Bitmap-Schrift. Die Messung erfasst
  das Zeichnen des Pattern-Editors im Softwarepuffer. Die Bildrate der
  Gesamtabbildung unter Last bleibt offen.

### Phase 4.3 · Geist in der allgemeinen Oberfläche

- Geist Regular zeichnet Beschriftungen, Listen, Textfelder und Dialogtexte.
  Buttons und Menüs verwenden Geist Medium, Dialogtitel und ausgewählte
  Überschriften Geist Semibold. Numerische PPUI-Werte und Listenindizes
  verwenden JetBrains Mono in festen Zellen. Die Schrifteinstellung des
  Pattern-Editors bleibt unabhängig.
- PPUI misst, kürzt und zeichnet mit denselben Glyphenbreiten. Popup-Größen
  und Menütrefferflächen verwenden die gemessene Breite. Editierbare Listen
  verwenden dieselben Pixelpositionen für Text, Mausklick, Editiercursor und
  horizontales Scrollen. Größere Buttons nutzen mehr Schriftfläche, wenn
  die Beschriftung hineinpasst.
- **Config → Fonts → Modern UI fonts** ist standardmäßig aktiv. Der
  Schalter wird als `MODERNUITEXT` gespeichert. Bitmap-Zeichen bleiben für
  Tracker-Sonderzeichen, Transport-Symbole und fehlende Glyphen verfügbar.
- Geprüft auf macOS arm64 mit einem Release-Build und isolierten
  Konfigurationen für 1× und 2×. Im App-Fenster geprüft wurden Hauptansicht,
  Pattern-Kontextmenü, Hilfe, Dateibrowser, Einstellungen, Songtitelfeld,
  Instrumenten- und Sample-Listen mit `milky.xm` sowie die Rückschaltung
  auf Bitmap-Schrift. Die gespeicherten Werte für Skalierung, allgemeine
  Schriften und Pattern-Schrift wurden überprüft.
- Automatisiert geprüft wurden proportionale und feste Breiten, Kürzung
  bei knappen Pixelbreiten, Menügrenzen und Untermenütreffer, Texteingabe und
  Rücktaste an Mausklickpositionen sowie pixelgleiche Transport-Symbole.
  Die Pattern-Tests bei 1× und 2× für Eingabe, Cursor, Auswahl, Scrollen
  und Glyphengrenzen bestanden erneut. `theday.xm` wurde über den Mixer
  zu PCM abgespielt, separat gespeichert und erneut geladen.
- Offen bleiben der Sichttest aller Dialogvarianten, der kleinsten
  unterstützten Fenstergröße und die Prüfung nicht-ASCII-Dateinamen.
  Die bestehenden Textfelder und Tracker-Zeichen verwenden weiterhin ihre
  bisherige Byte-Kodierung.

### Phase 4.4 · Retina- und HiDPI-Rendering

- Cocoa ermittelt die verfügbare Fläche in Backing-Pixeln und richtet den
  Inhalts-Viewport am logischen Seitenverhältnis aus. Der Software-Puffer
  und die OpenGL-Textur haben die Abmessungen dieses Viewports. OpenGL
  reserviert Texturspeicher bei Größenänderungen und aktualisiert die
  Bilddaten ansonsten mit `glTexSubImage2D`. Die Ausgabe nutzt die
  nächstgelegenen Texel ohne Mipmaps.
- Layout, Auswahl und Eingabe verwenden die bisherigen logischen Einheiten.
  Der skalierte BGR24-Renderer setzt Flächen, Linien und Bitmap-Glyphen
  direkt im physischen Puffer um. Mausereignisse verwenden die inverse
  Abbildung des Viewports, auch bei gebrochenen Größenverhältnissen.
  Andere Plattformen verwenden weiterhin ihre bisherigen Display-Adapter.
- Die Cocoa-Fenstervergrößerung unter **Config → Layout → Magnify** ist
  unabhängig von der Display-Pixeldichte. Sie nutzt den neuen Schlüssel
  `COCOAUIZOOM`, damit ältere Konfigurationen mit der bisherigen
  Fenstergröße starten. Bei Platzmangel wird die Startvergrößerung begrenzt.
  Fenstergrößen- und Backing-Änderungen lösen eine Neuberechnung aus.
- FreeType rasterisiert Geist und JetBrains Mono in der tatsächlich
  benötigten Pixelgröße. Der Glyph-Cache unterscheidet diese Größen.
  Textbreiten, Grundlinien und Tracker-Zellen bleiben logisch definiert.
  Bitmap-Fallbacks werden am physischen Pixelraster gezeichnet.
- **Geprüft:** macOS-arm64-Release-Build und Start bei der kleinsten
  unterstützten logischen Größe von 640 × 480. Auf dem Retina-Display
  belegte der Inhalts-Viewport zunächst 1280 × 960 Backing-Pixel.
  Bei einer Größenänderung zeichnete die App bis 2274 × 1706 Pixel neu.
  Schärfe, Mausklick, Tastaturnavigation und vertikales Scrollen wurden
  im vergrößerten Fenster geprüft. Der 1×-Vergleich lief im
  Cocoa-Kompatibilitätsmodus auf demselben Retina-Display. Gemessene
  OpenGL-Textur und Viewport waren 640 × 480 beziehungsweise 1280 × 960
  Pixel bei gleichem logischem Raster.
- **Automatisiert geprüft:** Linien und Clipping bei gebrochenen
  Skalierungsverhältnissen, inverse Mausabbildung, native Glyphenmasken und
  Cache-Einträge, Bitmap-Fallback, Pattern-Eingabe, Auswahl und Scrollen in
  beiden Richtungen bei 1× und 2×. `theday.xm` wurde geladen, zu PCM
  abgespielt, separat als XM gespeichert und erneut geladen.
- **Wiedergabemessung:** Auf demselben Apple-Silicon-Rechner mit macOS 27.3
  spielte eine instrumentierte Kopie des Release-Builds `milky.xm`
  bei 640 × 480 logischen Einheiten ab. Nach dem Aufwärmen lagen Median
  und Spanne in acht 1-Sekunden-Intervallen bei 1× bei 11,3 %
  (11,0–11,8 %) eines CPU-Kerns, 98,2 MiB (95,4–98,3 MiB) residentem
  Prozessspeicher und 60,0 (59,9–60,2) OpenGL-Bufferwechseln pro Sekunde.
  In neun Intervallen bei 2× waren es 20,5 % (20,0–21,0 %), 105,7 MiB
  (105,7–105,8 MiB) und 60,0 (59,9–60,1) Bufferwechsel pro Sekunde.
  Gezählt wurden Bufferwechsel der App. Die Bildrate des WindowServer
  wurde separat nicht gemessen.
- **Offen:** Sichtprüfung auf einem physischen 1×-Monitor, laufender
  Wechsel zwischen Displays unterschiedlicher Pixeldichte sowie Builds
  und HiDPI-Sichtprüfungen außerhalb von Cocoa.

#### Nachbesserung · Mauskoordinaten auf macOS

- Ein Klick auf CONFIG lag im View bei `(299, 94)` in logischen Einheiten.
  AppKit lieferte dafür Backing-Koordinaten mit nach oben laufender Y-Achse.
  Die vorherige Umrechnung las den Wert von oben und meldete etwa
  `(299, 385)` an den Tracker. Dadurch erhielt der Pattern-Editor den
  Klick und konnte den Record-Modus aktivieren.
- Die Eingabe behält jetzt den Ursprung des umgedrehten Cocoa-Views links
  oben. Backing-Abmessungen liefern den Pixelmaßstab. Der gemeinsame
  Viewport berücksichtigt die tatsächliche Fenstergröße und bildet die
  Position genau einmal auf das logische Raster ab. Der OpenGL-Renderpfad
  wurde für diesen Fix nicht geändert.
- Geprüft mit erzeugten AppKit-Mausereignissen für CONFIG, Abbrechen,
  RECORD, HELP und die Instrumentenliste. Alle Prüfungen bestanden im
  1×-Kompatibilitätsmodus bei 640 × 480 und 800 × 600 Pixeln sowie nativ
  bei 2× mit 1280 × 960 und 1600 × 1200 Pixeln. Der arm64-Release-Build
  war erfolgreich. Ein physischer 1×-Monitor stand weiterhin nicht zur
  Verfügung.

### Arbeiten

- Abstände und Gruppierung zunächst innerhalb der bestehenden Sektionen
  vereinheitlichen.
- Unnötige Rahmen reduzieren, ohne Informationsdichte zu verlieren.
- Erst danach zentrale Layoutmaße und feste Pixelpositionen überarbeiten.
- Hauptfunktionen an ihren vertrauten Positionen belassen.

### Fertig, wenn

- Bestehende Abläufe nicht mehr Schritte benötigen als zuvor.
- Kleine unterstützte Fenstergrößen ohne Überlappungen funktionieren.
- Pattern-, Sample- und Instrumentbereiche weiterhin schnell erreichbar sind.

## Phase 5: Tracker-Kanäle besser unterscheiden

### Phase 5.1a · PPUI-Buttons

Klickbare Flat-Buttons haben dezent gerundete Ecken, rahmenlose
Mocha-Flächen, abgestufte Zustandsfarben und eine kurze Markierung im
aktiven Zustand. Geist Medium bleibt die Button-Schrift. Größen,
Trefferflächen und Button-Ereignisse wurden beibehalten.

Der inkrementelle arm64-Build war erfolgreich. Softwarepuffer-Tests liefen
bei 1× und 2× für Zustände, Linksklick, Rechtsklick, Wiederholung und
Abbruch durch Herausziehen. Klassische Buttons und nicht klickbare
PPButton-Flächen waren im Vorher-Nachher-Vergleich pixelgleich. CONFIG und
der aktive Record-Button wurden zusätzlich im Retina-Fenster geprüft.

### Phase 5.1b · PPUI-Checkboxen und Radio-Buttons

Klickbare Flat-Checkboxen erhalten eine dezent abgerundete Fläche, einen
geometrischen Haken aus Pixelpaaren und dieselben Zustandsabstufungen wie
die Buttons aus 5.1a: Hover hellt die Fläche auf, gedrückt dunkelt sie ab,
der aktive Zustand ist kontrastreich, deaktivierte Zustände sind gedämpft.
Der Haken ersetzt das bisherige Bitmap-Symbol nur im modernen Modus.
Radio-Buttons behalten ihre 9×9-Trefferfläche; ausgewählte Items zeigen
einen gefüllten Innenpunkt in Textfarbe auf akzentuierter Kontur, statt
des bisherigen Drei-Pixel-Punkts. Alle Farben stammen aus den vorhandenen
PPUI-Rollen. Control-Abmessungen, Klickbereiche, Event- und Zustandslogik,
CheckboxLabel, klassische Darstellung und Radio-Item-Hover bleiben
unverändert.

#### Status

Der inkrementelle arm64-Release-Build mit vier parallelen Jobs war erfolgreich;
es traten nur bereits vorhandene Compiler-Warnungen auf. Ein temporärer
Softwarepuffer-Test außerhalb des Repositories prüfte die beiden Modi bei 1×
und 2× in 22 Einzelfällen: semantische Farben, geometrischer Haken, gefüllter
Auswahlpunkt, Hover-, Drück- und Deaktiviert-Zustand, einheitliche 2×2-Blöcke,
Linksklick und Ereignisanzahl, Label-Klick, vertikale und horizontale
Radiogruppen, deaktivierte Items sowie die unveränderte Auswahllogik. Alle 22
Prüfungen bestanden. Zwei anfängliche Fehlschläge lagen an falschen
Skalierungsparametern beziehungsweise einem falschen Ereigniszähler im
Testaufbau und wurden korrigiert.

Der Vergleich der erzeugten Bilder bei 1× und 2× bestätigte abgerundete
Checkboxen, den kontrastreichen Haken, den gefüllten Radio-Punkt und die
gedämpften deaktivierten Zustände. Nach einer Korrektur des Hover-Faktors
bleibt der Haken auch im Hover-Zustand deutlich lesbar. Im klassischen Modus
war die Checkbox pixelgleich mit dem gekapselten `PPButton`; die klassische
Radio-Zeichnung und -Auswahl liefen unverändert.

Die App startete mit isolierter Konfiguration auf Apple Silicon; OpenGL,
Shader und Core Audio initialisierten ohne Abbruch, und der Exit erfolgte
kontrolliert. `theday.xm` wurde über `milkycli` zu PCM gerendert. Nicht
durchgeführt wurden Klicktests im live-Fenster, ein Sichtvergleich des
klassischen Modus im live-Fenster und ein Speichern über die GUI; diese
Punkte bleiben offen.

### Phase 5.1c · PPUI-Scrollbars und Listen

Scrollbars erhalten im Flat-Modus eine dezente Mocha-Fläche, schmale
abgerundete Griffe und moderne Chevrons statt der bisherigen Dreiecke.
Hover und Drücken sind am Griff und an den Pfeiltasten erkennbar; die
Pfeile behalten ihre Funktion und ihre Trefferflächen. Die Listenauswahl
wird im Flat-Modus als dezent abgerundete Fläche gezeichnet. Farben
stammen weiterhin aus den vorhandenen PPUI-Rollen, die Geist-Typografie
bleibt unverändert. Maße, Scrollberechnung, Mausrad, Dragging,
Eventpfade und der klassische Modus bleiben erhalten.

#### Status

Der inkrementelle arm64-Release-Build mit vier parallelen Jobs war
erfolgreich; es traten nur bereits vorhandene Warnungen auf. Ein
temporärer Softwarepuffer-Test außerhalb des Repositories prüfte 30
Einzelfälle bei 1× und 2× im modernen und klassischen Modus: vertikale
und horizontale Griffe, Hintergrundflächen, Chevrons, Hover- und
Pressed-Zustand, Pfeilereignisse, Seitenklick, Dragging, abgerundete
Listenauswahl, vertikales und horizontales Mausrad, Listenauswahl per
Maus sowie die klassische rechteckige Auswahl. Alle 30 Prüfungen
bestanden. Ein anfänglicher Fehlschlag war ein echter Zeichenfehler beim
rechten Chevron (`drawLine` überspringt rückwärts laufende x-Werte) und
wurde behoben; weitere anfängliche Fehlschläge lagen an Koordinaten,
Fokus und Mausrad-Vorzeichen im Testaufbau.

Die erzeugten Bilder bei 1× und 2× wurden angesehen: Griffe, Chevrons
und die Listenauswahl sind klar und lesbar. Die App startete mit
isolierter Konfiguration; OpenGL, Shader und Core Audio initialisierten
ohne Abbruch, der Exit erfolgte kontrolliert. `theday.xm` wurde über
`milkycli` zu PCM gerendert. Nicht durchgeführt wurden Klicktests und
Scrollversuche im live-Fenster, ein Sichtvergleich des klassischen Modus
im live-Fenster und ein Speichern über die GUI; diese Punkte bleiben
offen.

### Phase 5.2a · Transport-Icons

Die vier Transportfunktionen Play Song, Play Pattern, Stop und Record
verwenden im Flat-Modus klare, durchgehend gefüllte geometrische Icons:
Dreieck, Dreieck mit Trennstrich, Quadrat und Kreis. Alle Formen sind in
der bestehenden Buttonfläche zentriert und gut sichtbar. Inaktive
Buttons bleiben neutral; der blaue Highlighter-Akzent erscheint nur an
der tatsächlich aktiven Wiedergabefunktion, der rote Record-Akzent nur
im Aufnahmezustand. Stop bleibt auch beim Drücken neutral. Farben und
Zustände kommen aus den vorhandenen Rollen. Buttons, Abmessungen,
Klickbereiche, Ereignisse, Tastaturkürzel und der klassische Modus
bleiben unverändert. Follow und Liveswitch behalten ihre bisherigen
Symbole.

#### Status

Der inkrementelle arm64-Release-Build mit vier parallelen Jobs war
erfolgreich; es traten nur bereits vorhandene Warnungen auf. Die manuelle
Sichtprüfung hatte gezeigt, dass Play, Pattern-Play und Stop gleichzeitig
blau wirkten. Ursache war keine Icon-Zustandslogik, sondern die alte
Zuweisung der_button-Flächenfarbe `TrackerConfig::colorHighLight_1` an
die ersten vier Transportbuttons im modernen Layoutaufbau. Diese
Zuweisung wurde entfernt; die Flächen bleiben neutral. Zusätzlich sind
alle Icons jetzt durchgehend gefüllt statt teils nur konturiert.

Ein temporärer Softwarepuffer-Test außerhalb des Repositories prüfte
nach der Korrektur 20 Einzelfälle bei 1× und 2× im modernen und
klassischen Modus: gefüllte neutrale Symbole, blaue Akzentfläche
ausschließlich bei aktiver Wiedergabe, neutrale Stop-Fläche auch im
gedrückten Zustand, rote Akzentfläche bei aktiver Aufnahme, keine dünnen
Konturen, flache Oberfläche ohne Schatten, einheitliche 2×2-Blöcke,
unveränderte Trefferfläche, ein Command pro Klick, unveränderter
Button-Text sowie pixelgleiche klassische Buttons mit und ohne
Icon-Override. Alle 20 Prüfungen bestanden. Dass `MAINMENU_EDIT` die
bestehende Record-Funktion ist, wurde im Ereignisgriff in `Tracker.cpp`
und in `updateRecordButton()` geprüft; die Wiedergabe- und
Aufnahmelogik selbst wurde nicht verändert.

Die erzeugten Bilder bei 1× und 2× wurden erneut angesehen: Die Symbole
sind klar gefüllt, zentriert und kontrastreich; nur das aktive Play ist
blau und das aktive Record rot. Die App startete mit isolierter
Konfiguration; OpenGL, Shader und Core Audio initialisierten ohne
Abbruch, der Exit erfolgte kontrolliert. Nicht durchgeführt wurden
Klicktests und Tastaturkürzel im live-Fenster, ein Sichtvergleich des
klassischen Modus im live-Fenster und ein Speichern über die GUI; diese
Punkte bleiben offen.

### Phase 5.2b · Numerische Anzeigen (BPM, TPB, Step, Octave, Pattern, Rows)

Die numerischen Wertefelder im modernen (Flat-)Modus werden mit JetBrains Mono
(PatternMono) gezeichnet. Die Felder besitzen eine dezent dunkle
Hintergrundfläche, kompakte natürliche Zeichenabstände, eine einheitliche
Zentrierung innerhalb des vorhandenen Wertefeldes und die bestehenden
Zahlenformate (führende Nullen, Hexadezimal) bleiben erhalten. Beschriftungen
verwenden den semibolden Ui-Stil. Klassischer UI-Modus und bestehende
Sichtbarkeitsregeln (versteckte Octave-/Mainvolume-Felder im Classic-Modus)
bleiben unverändert.

#### Status

Der inkrementelle arm64-Release-Build war erfolgreich; es traten nur bereits
vorhandene Compiler-Warnungen auf. Die App startet und initialisiert
OpenGL, Shader und Core Audio ohne Abbruch. Die numerischen Wertefelder
erhalten über `setIntValue`/`setHexValue` das `numeric`-Flag und werden im
Flat-Modus mit PatternMono, Panel-Hintergrund und Zentrierung dargestellt.
`setExtent()` für die Panel-Größen wird ausschließlich im Flat-Modus
angewendet (`if (!isClassic)`); der klassische UI-Modus bleibt vollständig
unverändert. Nicht durchgeführt wurden Sichtprüfungen im live-Fenster bei
1× und 2×, Plus-/Minus-Bedienung im live-Fenster, ein Sichtvergleich des
klassischen Modus im live-Fenster und ein Speichern über die GUI; diese
Punkte bleiben offen.

### Phase 5.2b.1 · High-DPI-Buttons und Transport-Symbole

Seit Phase 4.4 hat Cocoa einen Puffer in Backing-Pixeln. Die bisherigen
Button-Konturen und Transport-Symbole bestanden aus ganzen logischen
Pixeln, die im Backing-Puffer als vergrößerte Stufen erschienen. Der
Flat-Zeichenpfad berechnet jetzt die Teildeckung pro Backing-Pixel für
gerundete Ecken, Dreiecke und Kreise. Bei Einzelrepaints setzt er die
Ecken vor dem Mischen auf die Farbe des umgebenden Panels zurück.
Play, Pattern-Play, Stop und Record sind optisch aufeinander abgestimmt.
Neutrale Transportflächen verwenden die Mocha-Oberfläche. Die vorhandenen
Akzentrollen färben die Fläche bei aktiver Wiedergabe blau und bei
Aufnahme rot. In beiden Fällen erscheint das Symbol dunkel.
Textbuttons verwenden weiterhin Geist Medium. Classic Layout bestimmt
weiterhin die Anordnung und Symbolzuweisung, Flat die Darstellungsart.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Die Softwarepuffer bei exakt 1× und 2× wurden visuell verglichen. Tests
prüften Kantendeckung, wiederholtes Zeichnen, Hover, Drücken, aktive und
deaktivierte Zustände, Klick, Rechtsklick, Wiederholung, Abbruch beim
Herausziehen, Trefferflächen und die unabhängigen Layout- und
Flat-Schalter. Die geprüften Nicht-Flat-Buttons und passiven Flächen
waren gegenüber dem Checkpoint pixelgleich. Im Retina-Fenster mit
`milky.xm` wurden Song-Play per Eingabetaste sowie Pattern-Play, Stop
und Record per Mausklick geprüft. `theday.xm` wurde im Test geladen, zu
PCM abgespielt, separat gespeichert und erneut geladen.

Offen bleiben ein Live-Sichttest auf einem physischen 1×-Display, die
Live-Prüfung aller Layout- und Dialogvarianten, Builds auf anderen
Plattformen und das Speichern über die GUI.

### Phase 5.2c.1 · Modernes Transport-Layout

Das moderne Desktop-Layout mit Flat UI gruppiert Play, Pattern Play, Stop
und Record in vier 24 × 24 logischen Pixel großen Buttons mit je 2 Pixeln
Abstand. Follow, Datei, Editoren sowie Config und Help haben eigene Gruppen.
BPM, TPB, Octave und Step stehen horizontal darüber. Die Labels verwenden
Geist, die Werte JetBrains Mono. Kompakte Plus-/Minus-Tasten nutzen die
dunklere Mocha-Fläche der Wertefelder. Rundungen und Anti-Aliasing stammen
aus Phase 5.2b.1. Die Control-IDs, Containerzuordnung und Ereignispfade
bleiben bestehen. Obere Sektionshöhe und Pattern-Editor bleiben für 5.2c.2
unverändert.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 logischen Pixeln wurden alle vier Kombinationen aus Classic
Layout und Flat UI im Softwarepuffer bei 1× und 2× geprüft. Die drei
Kombinationen außerhalb des neuen Layouts waren gegenüber dem vorherigen
Build pixelgleich. Für die Toolbar wurden Buttonabstände, Trefferflächen,
Transportaktionen, Follow, Plus/Minus für alle vier Werte sowie die
Wechsel zwischen Instrument- und Sample-Editor geprüft. Im nativen
2×-Fenster mit `milky.xm` wurden der Sitz der Controls, Song-Play per
Eingabetaste, Pattern-Play, Stop, Record und BPM per Mausklick sowie
Instrument-, Sample- und Hilfe-Ansicht geprüft. `theday.xm` wurde im
Test geladen, zu PCM abgespielt, separat gespeichert und erneut geladen.

Offen bleiben ein physischer 1×-Sichttest, ein separater Low-Res-Build,
Live-Prüfungen bei gebrochener Skalierung und Speichern über die GUI.

### Phase 5.2c.2 · Kompakter Kopfbereich

Im modernen Desktop-Layout mit Flat UI sinkt die Kopfhöhe vor den
Scopes von 118 auf 106 logische Pixel. Pattern und Rows stehen
nebeneinander. Die Orderliste und die Instrumenten- und Sample-Listen
sind kompakter. Bei 640 Pixeln Breite haben die Instrumentenaktionen
eigene Trefferflächen neben Round Robin. Scopes und Pattern-Editor
beginnen 12 Pixel weiter oben. Die Transportbuttons bleiben 24 × 24
Pixel groß und behalten ihre Abstände, Typografie und Kantenglättung.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 logischen Pixeln stieg die Zahl vollständig gezeichneter
Pattern-Zeilen mit der Standardschrift und sichtbaren Scopes im
Vergleich zu 5.2c.1 von 33 auf 35. Gezählt wurden die gerenderten
Zeilennummern unter gleichen Bedingungen bei 1× und 2×. Die drei
anderen Desktop-Kombinationen blieben in beiden Softwarepuffern
pixelgleich. Geprüft wurden Trefferflächen, Orderlisten-Umschaltung,
Zahlenfelder, Transport, Pattern-Auswahl und Sektionswechsel.
Im 2×-Fenster mit `milky.xm` wurden Kopfbereich, Orderliste, Rows,
Listen- und Pattern-Auswahl sowie Instrument-, Sample- und Dateiansicht
visuell geprüft. `theday.xm` wurde im Test geladen, zu PCM abgespielt,
separat gespeichert und erneut geladen.

Offen bleiben ein physischer 1×-Sichttest, ein separater Low-Res-Build
und Speichern über die GUI.

#### Nachbesserung · Höhe der Einstellungen

Die Einstellungen benötigen 118 logische Pixel. Im kompakten
Desktop-Layout mit Flat UI begannen die Scopes schon bei 106 Pixeln
und überdeckten die untere Bedienzeile. Solange die Einstellungen
sichtbar sind, bestimmt ihre tatsächliche Höhe den Beginn der Scopes.
Der Pattern-Editor verschiebt seine Oberkante entsprechend und behält
seine Unterkante. Beim Schließen gilt wieder die kompakte Kopfhöhe.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 wurden alle 15 Einstellungsseiten, die Navigation und die
Positionen der Controls im Softwarepuffer bei 1× und 2× geprüft. Öffnen,
Anwenden, Bestätigen und Abbrechen wurden getestet. Mit sichtbaren
Scopes wechselte die Zahl vollständiger Pattern-Zeilen von 35 auf 33
und beim Schließen zurück auf 35. Die drei übrigen Desktop-Kombinationen
behielten ihre Geometrie. Im Retina-Fenster wurden alle Tabs und
Unterseiten durchgeklickt. Die Fenstergröße wurde bei geöffneten
Einstellungen von 640 × 480 auf 800 × 600 Inhaltspunkte geändert.
Tabwechsel und Schließen funktionierten auch nach der Größenänderung.
Ein physischer 1×-Sichttest bleibt offen.

#### Nachbesserung · Footer und Einstellungsnavigation

Das Verschieben der Scopes hatte nur die Außenposition geändert.
Die separate Hintergrundfläche zeichnete weiterhin ab Zeile 106 und
übermalte die Aktionsbuttons. Jetzt folgt sie der Position des
Scopes-Controls. Der Einstellungscontainer bleibt 118 logische Pixel hoch.

Im modernen Flat-Layout ist die Navigation 128 Pixel breit. Die
17 Pixel hohen Tabs verwenden linksbündige Geist-Medium-Beschriftungen.
Mauve markiert den aktiven Tab. Kleine Pfeilglyphen blättern weiter durch
die vorhandenen Unterseiten. OK, Apply und Cancel liegen vollständig
innerhalb des Einstellungscontainers.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 wurden alle 15 Seiten im 1×- und 2×-Softwarepuffer
durchlaufen. Ein zusätzlicher Test bestätigte, dass ein separater
Scopes-Repaint keinen Pixel des Einstellungsbereichs überschreibt.
Im Retina-Fenster wurden alle Gruppen und Unterseiten vollständig
aufgenommen sowie die tatsächlichen Footer-Buttons Apply, OK und Cancel
per Maus ausgelöst. Nach dem Schließen waren wieder 35 Pattern-Zeilen
sichtbar. Die anderen Desktop-Kombinationen behielten ihre Geometrie.
Ein physischer 1×-Sichttest bleibt offen.

#### Nachbesserung · Follow-Symbol

Der Follow-Button neben Record verwendet im modernen Desktop-Layout
mit Flat UI einen geometrischen Abwärtspfeil, dessen Kanten direkt
im Backing-Pixelraster geglättet werden. Inaktiv steht der helle Pfeil
auf der neutralen Mocha-Fläche. Aktiv zeigt die vorhandene blaue
Akzentrolle den Zustand mit dunklem Pfeil. Die alte Markierung am
unteren Rand entfällt. Größe, Trefferfläche und gekoppelter Zustand
mit dem Follow-Schalter im Titelbereich bleiben erhalten.

Der inkrementelle Build lief mit maximal vier Jobs durch. Die 1×-
und 2×-Softwarepuffer wurden für Farben, Kantendeckung, Trefferfläche
und das Umschalten beider Follow-Schalter geprüft. Die drei übrigen
Desktop-Kombinationen waren bei beiden Skalierungen pixelgleich.
Im nativen Retina-Fenster wurde der Button per Maus ausgeschaltet
und wieder eingeschaltet. Ein physischer 1×-Sichttest bleibt offen.

### Phase 5.3b · Instrument- und Sample-Listen

Die beiden Hauptlisten im modernen Desktop-Layout mit Flat UI nutzen
Geist Semibold für Überschriften, Geist Regular für Namen und JetBrains
Mono für Nummern. Die Option für moderne UI-Schriften steuert weiterhin
den Bitmap-Fallback. Instrumentnummern nutzen die Mauve-Rolle der
Pattern-Effekte, Sample-Nummern die Teal-Rolle der Sample-Wellenform.
Einträge ohne Namen erhalten neutral gedämpfte Nummern. Fokus,
Auswahlflächen, Rahmen und Trennlinien nutzen die vorhandenen
Listenfarben. Listengeometrie und sichtbare Zeilen bleiben erhalten.
Die Gestaltung ist ausdrücklich nur für die zwei Hauptlisten aktiviert.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 wurden die Softwarepuffer bei 1× und 2× geprüft, darunter
lange und leere Namen, Nummernfarben, Fokuswechsel, Bitmap-Fallback,
Scrollen, Tastaturnavigation und Inline-Umbenennung. Die drei übrigen
Desktop-Kombinationen waren bei beiden Skalierungen pixelgleich.
Im Retina-Fenster wurde eine Sample-Umbenennung an einer temporären
XM-Kopie beim Instrumentwechsel übernommen. Die Instrument- und
Sample-Zuordnung blieb dabei korrekt. `theday.xm` wurde im Test
geladen, zu PCM abgespielt, separat gespeichert und erneut geladen.

Offen bleiben ein physischer 1×-Sichttest, ein separater Live-Test der
Auswahldialoge und ein Low-Res-Build.

### Phase 5.3c.2 · Waveform-Vorschau in der Sample-Liste

Im modernen Desktop-Flat-Layout erscheint rechts neben der Sample-Liste
eine passive Vorschau, sobald nach 8 Pixeln Abstand und 4 Pixeln Außenrand
mindestens 144 logische Pixel übrig sind. Bei 640 und 800 Pixeln bleibt
sie ausgeblendet. Bei 960 und 1024 Pixeln stehen 150 beziehungsweise
214 Pixel zur Verfügung. Listen, Trefferflächen und Pattern-Geometrie
behalten ihre bisherigen Maße.

Die Vorschau zeigt eine Teal-Wellenform auf Mantle mit dezenter
Mittellinie. Geist zeichnet den Namen und JetBrains Mono die Zahlen
für Sample-Länge und Bittiefe. Ein vorhandener Loop-Typ erscheint,
wenn die Metadatenzeile Platz bietet. Ein leerer Slot zeigt
„Empty sample“. Ein stilles Sample zeigt eine flache Teal-Linie.

Minima und Maxima werden über den bestehenden Sample-Zugriff pro
physischer Pixelspalte ermittelt. Der Cache enthält das angezeigte
Sample. Eine andere Backing-Breite baut die Hüllkurve neu auf, eine
reine Backing-Höhenänderung aktualisiert nur die Zeichenmaske.
Sample- und Instrumentwechsel, Tabwechsel und Sample-Änderungen
aktualisieren die Vorschau. Gewöhnliche Repaints verwenden den Cache.
Bei ausgeblendeter Vorschau entfällt die Berechnung.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Bei 640, 800, 960 und 1024 logischen Pixeln wurden 1× und 2× geprüft,
einschließlich Einzelimpulsen, 8- und 16-Bit-Daten, leeren und stillen
Samples, Laden, Löschen, Bearbeitung, Undo/Redo, Kopieren und Tauschen.
Sample-, Instrument-, Tab- und Sektionswechsel sowie Cursorbewegung
im Pattern-Editor wurden geprüft. Im nativen Retina-Fenster bei 960
logischen Pixeln wurden Sample-Auswahl, Wellenform, Leerzustand und das
Ausblenden beim Öffnen der Einstellungen visuell geprüft.

### Phase 5.4b · Moderne Kanalnummern

Im modernen Desktop-Layout mit Flat UI zeichnen Pattern-Kopf und
Scopes ihre Kanalnummern mit JetBrains Mono im vorhandenen HiDPI-Pfad.
Die Pattern-Nummern folgen `PATTERNMONO`, die Scope-Nummern
`MODERNUITEXT`. Beide Pfade behalten ihren Bitmap-Fallback und die
bisherige dezimale Nummerierung. Gemutete Nummern sind gedämpft, die
Mute-Beschriftungen bleiben sichtbar. Aufnahmebereite Scopes behalten
ihr Aufnahmesymbol und verwenden dessen Farbrolle auch für die Nummer.
Zellmaße, Trefferflächen, Scrollen und Wellenformen bleiben unverändert.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 wurden 1× und 2×, beide Schriftoptionen unabhängig
voneinander und Scopes mit 8, 18, 32 und 64 Kanälen geprüft. Die Tests
umfassten schmale und umgebrochene Kanäle sowie Mute und
Aufnahmebereitschaft. Die drei übrigen Desktop-Kombinationen behielten
ihre Bitmap-Nummern. Im Retina-Fenster wurden Mute und
Aufnahmebereitschaft per Links- und Rechtsklick geprüft. Ein physischer
1×-Sichttest bleibt offen.

#### Nachbesserung · Mute- und Statusbeschriftungen

Im modernen Desktop-Layout mit Flat UI zeichnen Scopes und Pattern-Kopf
den Mute-Status in Geist Medium. Der Pattern-Status verwendet Geist
Regular mit gemischter Groß- und Kleinschreibung. Beide Beschriftungen
folgen `MODERNUITEXT` und behalten ihren Bitmap-Fallback. Die
Kanalnummern im Pattern-Kopf folgen weiterhin separat `PATTERNMONO`.
Die Scopes zeigen Aufnahmebereitschaft mit einem kleinen roten Kreis,
der im Backing-Pixelraster ohne Schatten geglättet wird. Geometrie und
Bedienung bleiben erhalten.

Der inkrementelle arm64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 wurden 1× und 2×, beide Schriftoptionen, Mute bei schmalen
und umgebrochenen Scopes, der Hinweiswechsel und die Kantendeckung des
Aufnahmesymbols geprüft. Die drei übrigen Desktop-Kombinationen waren
pixelgleich. Im Retina-Fenster wurden Mute, Aufnahmebereitschaft und
der Wechsel vom Notenhinweis zur Effektbeschreibung visuell geprüft.
Ein physischer 1×-Sichttest bleibt offen.

### Phase 5.4c · Pattern-Kontrast und Kanaltrennlinien

Im modernen Desktop-Layout mit Flat UI werden leere Pattern-Zellen dezenter
dargestellt, während tatsächliche Noten und Parameter kontrastreich
hervortreten. Kanaltrennlinien sind dünner und kontrastärmer. Die verbleibenden
3D-Effekte der Kanalüberschriften (Spaltenköpfe) wurden entfernt und durch
eine flache, dezente Hintergrundfarbe ersetzt. Rhythmische Zeilenmarkierungen
(Primary/Secondary) bleiben klar erkennbar. Alle Farben stammen aus den
vorhandenen Catppuccin-Mocha Rollen
(`colorPatternEditorNote`, `colorPatternEditorInstrument`,
`colorPatternEditorVolume`, `colorPatternEditorEffect`,
`colorPatternEditorOperand`, `colorRowHighLight_1/2`, `colorThemeMain`).
Semantisch leere Felder (alle Werte auf Default) werden von tatsächlichen
Inhalten unterschieden; Note-Off und Sonderzeichen bleiben erhalten.
Platzhalterpunkte ('\xf4') werden mit 25% der jeweiligen semantischen
Parameterfarbe und 75% des lokalen Zeilenhintergrunds dargestellt, sodass
Noten-Platzhalter grün, Instrument-Platzhalter gelb, Volume-Platzhalter
orange und Effekt-Platzhalter violett bleiben, aber deutlich zurücktreten.
Jedes Parameterfeld wird individuell geprüft: leere Felder innerhalb
teilweise befüllter Pattern-Zellen werden ebenfalls gedimmt, während
befüllte Felder 100% Deckkraft behalten. Tatsächliche Musikdaten behalten
100% Deckkraft. Die `ptNoteLimit`-Prüfung wird nicht auf Platzhalter-Noten
(Note==0) angewendet. Ein früherer Fehler, bei dem bei `effnum > 2` der
zweite Effekt fälschlich vom ersten Effekt-Wert für die Platzhalter-Erkennung
abgeleitet wurde (z.B. E91 wurde abgedunkelt wenn der erste Effekt leer war),
ist behoben: Die Platzhalter-Prüfung basiert jetzt auf den tatsächlich
angezeigten Effektwerten. Benutzerdefinierte Farbpaletten werden respektiert.
Cursor, Auswahl und Wiedergabeposition bleiben unverändert. Die Cursorzeile
verwendet bei aktivierter Standardpalette Catppuccin Mocha Surface 1 (#45475A).
Zeichenabstände, Zellmaße, Trefferflächen und Scrolllogik bleiben bestehen.

#### Status

Der inkrementelle arm64-Release-Build mit vier parallelen Jobs war
erfolgreich; es traten nur bereits vorhandene Compiler-Warnungen auf.
Die App startet und initialisiert OpenGL, Shader und Core Audio ohne
Abbruch. Die Standardfarbpalette wurde auf Catppuccin Mocha korrigiert:
Hintergrund #11111B, rhythmische Zeilen #181825, aktive Zeile #313244,
Auswahl #45475A, aktive Cursorzelle #89B4FA, Noten #A6E3A1, Instrumente
#94E2D5, Volume #89DCEB, Effekte/Operanden #CBA6F7, Zeilennummern #A6ADC8,
Kanaltrennlinien #313244. Die Cursorzeile verwendet bei aktivierter
Standardpalette #45475A (Surface 1). Keine gelben, orangefarbenen oder
bräunlichen Akzente im modernen Standard-Pattern-Editor. Die
Rendering-Geometrie (slotSize, cursorPositions, Zeichenpositionen,
Trefferflächen) basiert auf gemeinsamen Font-Metriken und ist konsistent
zwischen Kanalüberschriften, Kanaltrennlinien, Cursor, Auswahl und
Maus-Trefferflächen. Im Flat-Modus werden leere Zellen mit gedämpfter
Textfarbe gezeichnet, nicht-leere Zellen behalten ihre TrackerConfig-Farben,
und Kanaltrennlinien werden als einzelne gedämpfte Linie statt 3-Pixel-3D-Effekt
dargestellt. Die Kanalüberschriften verwenden eine flache Hintergrundfarbe
statt des vertikalen 3D-Schattierungs-Effekts. Platzhalterpunkte werden
mit 25% der semantischen Parameterfarbe und 75% des lokalen Hintergrunds
dargestellt. Teilweise befüllte Pattern-Zellen werden pro Parameterfeld
individuell gedimmt. Die `ptNoteLimit`-Prüfung wird nicht auf
Platzhalter-Noten angewendet. Nicht durchgeführt wurden Sichtprüfungen im
live-Fenster bei 1× und 2× mit leeren und befüllten Patterns (insbesondere
Module mit mehreren Effektspalten wie universalnetwork2_real.xm), ein
Regressionstest der übrigen Layout-Kombinationen (Classic Layout,
Nicht-Flat UI) und ein Speichern über die GUI; diese Punkte bleiben offen.

#### Nachbesserung · Zentrale sektionsabhängige Höhenverwaltung (Bugfix)

Im modernen Flat-Layout wurden untere Bedienelemente des Dateibrowsers und
anderer oberer Sektionen abgeschnitten, weil die Container-Höhe fix auf
106 Pixeln gesetzt wurde, während die enthaltenen Controls (insbesondere
RadioGroups bis 56 Pixeln Höhe) mehr Platz benötigten.

Die Layout-Logik wurde zentral um `UPPERSECTIONDEFAULTHEIGHTWOINS()` neu
strukturiert:

- Kompakte Hauptansicht: 106 logische Pixel (unverändert).
- Sichtbare Sektionen (Dateibrowser, Einstellungen, …): erhalten ihre
  tatsächlich benötigte Container-Höhe (mindestens 118 Pixel für den
  Dateibrowser, entsprechend der Einstellungs-Seitenhöhe für Settings).
- Scopes und Pattern-Editor werden bei jedem Sektionswechsel konsistent
  auf `UPPERSECTIONDEFAULTHEIGHTWOINS()` bzw. `UPPERSECTIONDEFAULTHEIGHT()`
  neu positioniert und dimensioniert (früherer Early Return bei delta == 0
  entfernt).
- Beim Schließen einer Sektion wird automatisch das kompakte Hauptlayout
  (106 Pixel) wiederhergestellt.

Konkrete Änderungen:

1. `src/tracker/SectionDiskMenu.cpp`:
   - Container wird mit voller Höhe `UPPERLEFTSECTIONHEIGHT` (118) erstellt
     statt auf 106 Pixel gekappt.
   - Alle `maxRadioHeight`-Kappen für die fünf RadioGroups (Song, Pattern,
     Track, Instr., Sample) entfernt; ursprüngliche Höhen (42, 30, 30, 45,
     56 Pixel) wiederhergestellt.
   - Keine Bedienelemente werden verkleinert, versteckt oder abgeschnitten.

2. `src/tracker/Tracker.cpp`:
   - `UPPERSECTIONDEFAULTHEIGHTWOINS()` gibt sektionsabhängig die
     tatsächliche sichtbare Container-Höhe zurück (Einstellungen, DiskMenu,
     oder 106 im kompakten Hauptlayout).
   - `rearrangePatternEditorControl()` setzt Scopes und Pattern-Editor bei
     jedem Aufruf konsistent neu (kein Early Return mehr).

Der inkrementelle arm64-Release-Build mit vier parallelen Jobs war
erfolgreich. Die App startet ohne Abbruch. Nicht durchgeführt wurden
interaktive Sichtprüfungen des Dateibrowsers bei 1× und 2×, ein
Regressionstest der Einstellungsseiten, Instrument- und Sample-Editoren im
Live-Fenster sowie wiederholte Sektionswechsel; diese Punkte bleiben offen.

#### Nachbesserung · Zeichenraster und Effekte im Pattern-Editor

Die Effektspalte zeichnete nach dem Checkpoint `78b81d6` den
zweistelligen Text der Lautstärkespalte erneut. Das zweite Zeichen ragte
in den Operanden. Jetzt werden ein Effektzeichen und zwei Operandenziffern
aus demselben Effektpaar formatiert. Bei einem gespeicherten Effekt zeigt
und bearbeitet der Editor diesen als Haupteffekt. Ab zwei gespeicherten
Effekten verwendet er den ersten als Lautstärkebefehl und den zweiten als
Haupteffekt. Weitere gespeicherte Effekte bleiben erhalten.

Das Zeichenraster liefert Feldpositionen und Kanalbreite für
Zeichen, Kanalüberschriften, Trennlinien, Cursor, Auswahl und Maus.
Die Zeilenzeichnung und die Maustreffflächen beginnen auf derselben Höhe.
Im modernen Flat-Layout mit JetBrains Mono entfällt der zusätzliche
Pixelabstand zwischen Effektzeichen und Operand. Die Zeichenzelle wird
um einen weiteren Pixel schmaler, wenn die Vektor- und Bitmap-Glyphen
in die kleinere Zelle passen. `SPACING` bleibt der zusätzliche Abstand
zwischen Note, Instrument, Lautstärke und Effekt. Classic Layout und
Bitmap-Modus behalten ihre Zeichenabstände. Die semantischen
Platzhalterfarben behalten 25 Prozent Deckkraft.

Beim Sektionswechsel bleibt die Unterkante des Pattern-Editors erhalten.
Dateibrowser, Instrument- und Sample-Editor wurden bei 1× und 2× geprüft.

Der inkrementelle ARM64-Release-Build lief mit vier Jobs durch.
`universalnetwork2_real.xm`, `milky.xm` und `slumberjack.xm`
wurden im 1×- und 2×-Softwarepuffer sowie im nativen Retina-Fenster
visuell geprüft. Sie wurden auch zu PCM abgespielt, als separate XM-Dateien gespeichert
und erneut geladen. Die Bedienprüfung im Softwarepuffer umfasste
Maus, Tastatur, Cursor, Auswahl und beide Scrollrichtungen in den vier
Layout-Kombinationen, mit allen Pattern-Schriftgrößen und `SPACING`
von 0 bis 31. Testpatterns deckten null bis vier gespeicherte Effekte
ab. Die SHA-256-Prüfsummen der Originaldateien blieben gleich.

### Arbeiten

- Eine kleine, wiederholbare Folge zurückhaltender Kanalakzente definieren.
- Kanalakzente von Cursor, Auswahl, aktueller Zeile und Aufnahmezustand trennen.
- Nicht nur Farbe verwenden, sondern auch Trennlinien oder Helligkeitswechsel.
- Optionalen neutralen Modus als Rückweg vorsehen.

### Fertig, wenn

- Benachbarte Kanäle schneller unterscheidbar sind.
- Noten-, Instrument-, Lautstärke- und Effektfarben kontrastreich bleiben.
- Navigation, Eingabe und Pattern-Daten unverändert funktionieren.

### Phase 5.4e · Kühles Catppuccin Mocha im Pattern-Editor

Die Standardpalette und das mitgelieferte Mocha-Preset A nutzen dieselbe
Definition. Noten verwenden `#A6E3A1`, Instrumente `#94E2D5`, Lautstärke
`#89DCEB` und Effekte samt Operanden `#CBA6F7`. Der moderne Pattern-Editor
verwendet `#11111B` als Hintergrund, `#181825` für rhythmische Zeilen,
`#313244` für die aktive Zeile, `#45475A` für die Auswahl, `#89B4FA`
für den Cursor und `#A6ADC8` für Zeilennummern.

Die aktive Zeile, der Auswahlblock und der Cursor behalten beim Überlagern
ihre eigenen Farben. Die Wiedergabezeile mischt Zeilen- und Auswahlfarbe,
und der Aufnahmemodus akzentuiert den Rand der aktiven Zeile.
Platzhalter übernehmen 25 Prozent der jeweiligen Feldfarbe über dem
tatsächlichen Zeilen-, Auswahl- oder Cursorhintergrund. Vorhandene
Palettenwerte werden weiterhin aus der Konfiguration geladen. Die
Farbindizes, das Exportformat und das Zeichenraster bleiben erhalten.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Bei 1× und 2× wurden Standardpalette und geladenes Mocha-Preset mit
identischer Darstellung im Softwarepuffer geprüft. Im nativen Retina-Fenster
wurde `universalnetwork2_real.xm` mit frischer Konfiguration und nach
dem Laden von Preset A in den Farbeinstellungen geprüft. Die Pixelprüfung
umfasste aktive Zeile, Auswahl, Cursor, Aufnahme, Wiedergabe, stummgeschaltete
Kanäle und Platzhalter. Eine benutzerdefinierte Palette wurde über den
vorhandenen Palettencodec serialisiert, geladen und im Renderer geprüft.
Die SHA-256-Prüfsummen der Original-XMs blieben gleich.

### Native macOS-Titelleiste

Das Cocoa-Hauptfenster verwendet Mantle (`#181825`) als sRGB-Hintergrund.
Der transparente Titelleistenhintergrund lässt diese Fensterfarbe durch.
AppKit zeichnet den Titel und die Fensterbuttons weiterhin selbst.
Die Schriftfarbe des nativen Fenstertitels folgt Dark Aqua.
Der Tracker-Inhalt beginnt weiterhin unterhalb der Titelleiste.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Auf macOS 27.3 wurde das Retina-Fenster mit einer temporären Kopie von
`universalnetwork2_real.xm` visuell geprüft. Getestet wurden das Ziehen
an der Titelleiste, Minimieren und Wiederherstellen, der Vollbildwechsel
und die Größenänderung von 640 × 480 auf 800 × 600 Inhaltspunkte.
Klicks auf die Einstellungen und in die Pattern-Spalten sowie die
Cursornavigation funktionierten nach der Größenänderung.

### Phase 5.5a · Responsive Fenstergrundlage auf macOS

Im modernen Desktop-Flat-Layout entspricht ein AppKit-Inhaltspunkt
einer logischen Layout-Einheit. Die native Mindestgröße beträgt
640 × 480 Inhaltspunkte. Breite und Höhe lassen sich unabhängig ändern.
Magnify beeinflusst die Startgröße, Schrift und Tracker-Zellen behalten
ihre logischen Maße. Classic Layout und Non-Flat behalten ihren
bisherigen Skalierungspfad.

Beim Ziehen bleibt das zuletzt übernommene Layout sichtbar.
Nach dem Loslassen übernimmt Cocoa die neuen logischen Maße zusammen
mit dem Retina-Puffer und der Mausabbildung. Laufende Maus- und
Scrollbar-Interaktionen werden vor dem Umbau beendet. Der Pattern-Editor
nutzt die zusätzliche Breite und Höhe bis zu den sichtbaren Sektions-
und Tabgrenzen. Listen und feste Bedienelemente verwenden weiterhin
das kompakte Startraster. Eine beim Start vorhandene Waveform-Vorschau
bleibt an ihrer Position und wird bei Platzmangel ganz ausgeblendet.
Ein späteres Vergrößern erzeugt keine neue Vorschau.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Bei 1× und 2× im Softwarepuffer zeigte die geprüfte XM-Kopie beim
Verbreitern von 640 auf 900 Pixel 10 statt 7 sichtbare Kanalüberschriften.
Beim Erhöhen von 480 auf 660 Pixel stieg die Zahl sichtbarer
Zeilennummern von 35 auf 53. Maus, Cursor, Auswahl, beide
Scrollbar-Richtungen, Einstellungen, Dateibrowser, Instrument- und
Sample-Editor sowie Tabs wurden beim Vergrößern und Schrumpfen geprüft.
Im nativen Retina-Fenster wurden getrennte Breiten- und Höhenänderungen,
die Rückkehr zu 640 × 480, ein Klick im neu gewonnenen Bereich und das
Layout vor und nach dem Loslassen des Fensterrands visuell geprüft.

### Phase 5.5b.1 · Hintergrund und responsive Scopes

Im responsiven Modern-Flat-Layout liegt ein passives Vollflächen-Control
hinter allen Bedienelementen und füllt freie Flächen mit der semantischen
Rolle `TrackerConfig::colorThemeMain`. Das Control ist nicht klickbar,
ignoriert Maus-, Fokus- und Hover-Ereignisse und wird bei jeder
Größenänderung auf die neue Fensterfläche gesetzt. Dadurch bleiben
benutzerdefinierte Paletten wirksam. Die nativen Letterbox-Ränder der
Cocoa-Ausgabe übernehmen im responsiven Modus dieselbe Theme-Farbe;
Classic Layout und Non-Flat behalten ihren bisherigen schwarzen
Clear-Hintergrund.

Die Scopes übernehmen bei jeder Größenänderung die verfügbare
Fensterbreite. `ScopesControl::setSize()` aktualisiert gleichzeitig die
interne Sichtfläche (`visibleWidth`, `visibleHeight`) und den
Hintergrundbutton. Höhe, Kanalnummern, Mute-/Record-Zustände,
Trefferflächen und der Retina-Zeichenpfad bleiben unverändert.
Instrumentenliste, Sample-Liste und Waveform-Vorschau wurden nicht
umgebaut.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Die Softwarepuffer wurden bei 640 × 480, 800 × 600, 960 × 720 und
1024 × 768 sowie nach dem Verkleinern über 800 × 600 zurück auf
640 × 480 geprüft. Das geschah bei 1× im Cocoa-Kompatibilitätsmodus und
bei 2× auf dem Retina-Display. Kopfbereich und Scopes füllten die
zusätzliche Breite ohne schwarze Restflächen; die Scopes zeigten ihre
Kanäle über die volle Breite. Ein Test mit einer benutzerdefinierten
Palette (Theme-Rolle rot) färbte die freien Flächen erwartungsgemäß rot.
Classic Layout und Non-Flat starteten mit isolierter Konfiguration ohne
Abbruch; ein pixelbasierter Vorher-Vergleich dieser beiden Modi steht
noch aus. Ebenso offen sind eine Aufnahme der Letterbox-Ränder während
eines echten Live-Resize und ein physischer 1×-Monitor.

### Phase 5.5b.2 · Responsive Instrumenten- und Sample-Listen

Im responsiven Modern-Flat-Layout verteilt `layoutDesktopInstrumentLists()`
die verfügbare Breite rechts des 320 Pixel breiten Kopfblocks auf beide
Listen. Beide Listen sind immer gleich breit. Ohne sichtbare
Waveform-Vorschau nutzen sie die gesamte Restbreite bis auf den bisherigen
Außenrand. Ist eine beim Start vorhandene Vorschau sichtbar, bleiben die
Listen auf ihrer bevorzugten Breite von 236 Pixeln; die Vorschau erhält
mindestens 144 Pixel, 8 Pixel Abstand und 4 Pixel Außenrand. Wird die
Vorschau bei zu geringer Breite ausgeblendet, wachsen beide Listen wieder
über die volle Restbreite.

Die Überschrift der Sample-Liste, die Zap-/Load-/Save-Buttons der
Instrumentenliste sowie Clear/Load/Save der Sample-Liste werden an den
jeweils neuen Listenrändern ausgerichtet. Die Suche erfolgt direkt im
Kopfcontainer, weil dieselben Control-IDs auch in den Instrument- und
Sample-Editoren vorkommen. Schriften, Buttonmaße, Zeilenhöhen und
Scrollbarbreiten bleiben unverändert. Vor einer Größenänderung werden
Auswahl, Startposition und horizontale Scrollposition über
`saveState()`/`restoreState(false)` gesichert; eine laufende
Inline-Umbenennung bleibt erhalten. Die vorhandene Vorschau wird bei
sichtbarem Platz an die neue Listengeometrie gesetzt und ihr Cache bei
Größenänderung geleert. Eine dynamische Neuanlage der Vorschau folgt in
Phase 5.5b.3. Classic Layout und Non-Flat durchlaufen die neue
Layoutroutine nicht.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Geprüft wurden 640 × 480, 800 × 600, 960 × 720 und 1024 × 768 sowie
Verkleinern über 800 × 600 zurück auf 640 × 480 bei 1× im
Cocoa-Kompatibilitätsmodus und bei 2× auf dem Retina-Display. Zwei
Startvarianten wurden geprüft: Start bei 640 (keine Vorschau, Listen
füllen die Breite) und Start bei 960 (Vorschau vorhanden, Listen 236
Pixel breit, Vorschau 150 Pixel). Beim Schrumpfen von 1024 auf 800 wurde
die Vorschau ausgeblendet und die Listen nutzten die volle Breite; beim
erneuten Vergrößern auf 960 kehrte die Vorschau an die neue
Listengeometrie zurück. Überschriften, Aktionsbuttons, Scrollbars und
der Außenrand blieben ohne Überlappungen. Ein interaktiver Test von
Auswahl, Scrollen und Inline-Umbenennung im Live-Fenster sowie ein
pixelbasierter Vorher-Vergleich von Classic und Non-Flat stehen noch aus.

### Phase 5.5b.3 · Dynamische Waveform-Vorschau

Im responsiven Modern-Flat-Layout wird `SamplePreviewControl` einmalig
unabhängig von der Startbreite erzeugt und dem Kopfcontainer hinzugefügt.
Es gibt keine zweite Instanz und keine konkurrierende Breitenberechnung
mehr: `layoutDesktopInstrumentLists()` entscheidet allein über Position,
Größe und Sichtbarkeit. Bei mindestens 144 logischen Pixeln für die
Vorschau (ab etwa 954 Pixeln Fensterbreite) bleiben die Listen 236 Pixel
breit und die Vorschau wird eingeblendet. Reicht der Platz nicht, wird
sie vollständig ausgeblendet und beide Listen nutzen die volle
Restbreite. Dadurch erscheint die Vorschau auch dann automatisch, wenn
die Anwendung mit 640 × 480 startet und später vergrößert wird.

Die Vorschau wird bei Instrumentwechsel (`selectInstrument`),
Samplewechsel (bestehender `SectionSamples`-Pfad), Modulwechsel,
Sample-Umbenennung und Tabwechsel aktualisiert. Ein Modulwechsel leert
den Cache und zeichnet die Vorschau neu; ein Tabwechsel leert den Cache
und der abschließende Vollpaint zeichnet sie. Der Cache wird nur bei
geänderter Vorschaufläche, Modul-/Tabwechsel und Datenrevision verworfen,
nicht beim bloßen Ausblenden. Bei ausgeblendeter Vorschau kehrt `paint()`
vor jeder Wellenformberechnung zurück. Die Retina-Zeichenmaske und die
bestehenden semantischen Farben der Vorschau bleiben unverändert.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Geprüft wurden 640 × 480 → 800 × 600 → 960 × 720 → 1024 × 768 → 640 × 480
bei 1× im Cocoa-Kompatibilitätsmodus und bei 2× auf dem Retina-Display:
Bei 640 und 800 blieb die Vorschau ausgeblendet, bei 960 und 1024 erschien
sie, beim Zurückschrumpfen auf 640 verschwand sie wieder. Temporäre, nur
unter `/tmp` erzeugte XM-Testmodule deckten ein leeres Sample, ein stilles
Sample (flache Linie), ein 8-Bit- und ein 16-Bit-Sample ab. Zusätzlich
wurden Instrumentwechsel, Samplewechsel innerhalb eines Instruments sowie
zwei geöffnete Tabs mit unterschiedlichen Modulen geprüft; die Vorschau
zeigte jeweils das neue Sample. Die 8-Bit- und 16-Bit-Darstellung wurde
auch bei 2× kontrolliert. Classic Layout und Non-Flat starteten weiterhin
ohne Abbruch. Offen bleiben ein physischer 1×-Monitor, eine Aufnahme
während eines echten Live-Resize und eine separate Sichtprüfung der
Vorschau mit einer benutzerdefinierten Palette; die Vorschaufarben
entsprechen weiterhin dem Stand aus Phase 5.3c.2.

### Phase 5.5d.2 · Technische Grundlage der UI-Skalierung

Der responsive Modern-Flat-Modus trennt jetzt logische UI-Fläche und
Backing-Pixel. Die logische Fläche ist `Fensterpunkte ÷ UI-Faktor`;
die physische Auflösung und der Retina-Faktor bleiben unabhängig.
`PPGraphics_ScaledBGR24` übernimmt weiterhin die Abbildung, während
FreeType über `getRenderFontSize()` in der tatsächlichen Backing-Größe
rastert. Control-Metriken, Pattern-Zellen, Scrollbars und Trefferflächen
bleiben unverändert in logischen Einheiten.

Die Einstellung liegt im neuen Schlüssel `UISCALE` mit den Stufen 100,
125, 150, 175 und 200 Prozent. Neue Profile starten mit 150 Prozent,
bestehende Konfigurationen bleiben bei 100 Prozent. Die tatsächlich
angewendete Stufe wird beim Start aus der verfügbaren Bildschirmfläche
abgeleitet: Eine Stufe wird nur verwendet, wenn ein Fenster für die
logische Mindestgröße 640 × 480 hineinpasst. Andernfalls wird die
nächstniedrigere passende Stufe gewählt. Die Mindestfenstergröße wächst
mit dem UI-Faktor. `COCOAUIZOOM` sowie Classic Layout und Non-Flat
bleiben unverändert. Für Tests kann `UISCALE` als Umgebungsvariable
gesetzt werden; die sichtbare Einstellung ist in Phase 5.5d.3 umgesetzt.

Geändert wurden `getUIScalePercentFromDatabase()` in
`TrackerStartUp.cpp`, der Default in `buildDefaultSettings()`, die
Fenster-/Logikabbildung in `PPDisplayDevice` und die Umrechnung in
`CommitTrackerWindowSize()`. Die Mausabbildung verwendet weiterhin
`logicalSize` und den Viewport.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Geprüft wurden 100 %, 125 % und 150 % bei 1× und 2× sowie 175 % bei 1×
und 2×. Bei 100/125/150/175 Prozent entstanden aus 640 × 480 logischen
Pixeln physikalische Puffer von 1280 × 960, 1600 × 1200, 1920 × 1440
und 2240 × 1680 Pixeln bei 2×. Ein Test mit 200 Prozent ergab auf dem
verwendeten Display die effektive Stufe 175 Prozent, da 1280 × 960
Fensterpunkte nicht in die verfügbare Höhe passten. Die Mindestfenster
waren 640 × 480, 800 × 600, 960 × 720 und 1120 × 840 Punkte. Bei 150 %
wurde von 960 × 720 auf 1024 × 768 und zurück vergrößert; das Layout
blieb responsiv. Ein synthetischer Klick auf die logische CONFIG-Position
öffnete bei 125 % und 150 % die Einstellungen, womit Mausabbildung und
Trefferflächen bestätigt sind. `milky.xm` wurde bei 125 %, 150 % und
175 % im 2×-Puffer auf Pattern-Glyphen geprüft; sichtbares Clipping trat
nicht auf. Neue Profile speicherten `UISCALE=150`, bestehende Profile
`UISCALE=100`. Classic und Non-Flat starteten ohne Abbruch.

Offen bleiben eine erneute Skalenprüfung bei Displaywechsel, separate
Scrollbar-Drag- und Cursor-Klicktests sowie ein physischer 1×-Monitor. Bei 1024 Fensterpunkten
und 150 % entstand durch die unabhängige Ganzzahlrundung von Breite und
Höhe ein 1 Pixel hoher, theme-farbener Letterbox-Rand; die Mausabbildung
berücksichtigt ihn über den Viewport.

### Phase 5.5d.3 · UI-Scale-Einstellung im Layout

Unter **Config → Layout → Global** steht im responsiven Modern-Flat-Modus
eine Auswahl „UI Scale“ mit 100 %, 125 %, 150 %, 175 % und 200 % bereit.
Sie verwendet den vorhandenen Schlüssel `UISCALE`; Standardwerte und
Persistenz aus 5.5d.2 bleiben unverändert. Classic Layout und Non-Flat
blenden die Auswahl aus und behalten die bisherige Legacy-Scale-Auswahl.
Im responsiven Modus wird die Legacy-Auswahl ihrerseits ausgeblendet,
weil die unabhängige UI-Skalierung ihre Aufgabe übernimmt.

Nicht verfügbare Stufen werden anhand der tatsächlich nutzbaren
Bildschirmfläche deaktiviert. Ein Statusfeld zeigt gespeicherte und
effektiv verwendete Stufe, beispielsweise „Saved 200% / used 175%“.
Die Auswahl zeigt die effektiv wirksame Stufe; die gespeicherte Stufe
bleibt im Status sichtbar. Unter der Auswahl steht der Hinweis
„Restart required to apply changes.“ in zwei Zeilen. Die Radio-Buttons
verwenden die vorhandenen Catppuccin-Mocha-Rollen; warme Akzentfarben
wurden nicht eingeführt. Die Seite passt bei 640 × 480 logischen Pixeln
ohne abgeschnittene Labels.

Dafür wurden `PPRadioGroup::setItemEnabled()`, die nutzbare
Bildschirmfläche und die effektive Stufe über `PPScreen`/`PPDisplayDevice`
bereitgestellt. Die Einstellung liegt auf der Global-Seite der
Layout-Gruppe; `Ok`, `Apply` und `Cancel` verwenden die bestehenden
Pfade. `UISCALE` wurde in die Restart-Prüfung aufgenommen.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Bei 640 × 480 logischen Pixeln wurde die Seite bei 100 % und 150 %
UI-Skalierung geöffnet. Alle fünf Stufen, Statuszeile und Restart-Hinweis
waren vollständig sichtbar. Mit gespeicherten 200 % wurden 200 %
deaktiviert, 175 % als effektive Stufe markiert und „Saved 200% /
used 175%“ angezeigt; ein Klick auf die deaktivierte 200-%-Stufe änderte
den gespeicherten Wert nicht. Auswahl von 150 % und **Apply** speicherte
`UISCALE=150`, ließ die Einstellungen offen und zeigte den aktualisierten
Status. **Cancel** nach einer Änderung stellte den vorherigen Wert 200 %
wieder her. **Ok** speicherte 150 % und schloss die Einstellungen; ein
Neustart mit gespeicherten 125 % verwendete 125 % und lieferte bei 2×
einen Puffer von 1600 × 1200 Pixeln. Die Legacy-Scale-Zeile war im
responsiven Modus ausgeblendet. Classic und Non-Flat starteten weiterhin
ohne Abbruch.

Offen bleiben ein physischer 1×-Monitor, eine erneute Verfügbarkeits-
prüfung nach Displaywechsel, separate Scrollbar-/Cursor-Klicktests sowie
eine fotografische Prüfung des bestehenden Restart-Dialogs. Der
Restart-Hinweis im Layout und die Übernahme der gespeicherten Stufe nach
Neustart wurden geprüft. Die temporäre Umgebungsvariable `UISCALE` bleibt
für Entwicklungstests verfügbar.

### Phase 5.5d.4b · Frame-Pacing und Rendering-Optimierung (Untersuchung)

Die vorherige Messung von 807 `drawRect`-Aufrufen bei 449
DisplayLink-Ticks umfasste auch die Start- und Ladezeit. Nach dem
Zurücksetzen der Messzähler unmittelbar vor Wiedergabebeginn ergaben
sich im stabilen Lauf bei 100 %, 125 % und 150 % bereits **396–397
Uploads und Präsentationen bei 399 Ticks**. Während der Wiedergabe wurde
also im Ausgangszustand bereits etwa ein Voll-Upload pro Display-Tick
ausgeführt; die vermuteten mehrfachen Uploads pro Tick stammten
überwiegend aus der Startphase.

Ein versuchsweiser Present-Pending-Mechanismus wurde implementiert und
gemessen: Updates markierten den Framebuffer nur noch als schmutzig, der
DisplayLink präsentierte höchstens ein Bild pro Tick, unveränderte
Frames wurden nicht hochgeladen. Die Upload- und Präsentationszahl blieb
gegenüber dem Ausgangszustand gleich (396–397), die Zahl der
`drawRect`-Aufrufe verdoppelte sich jedoch durch verworfene
AppKit-Zeichenaufrufe (791–794). Die durchschnittliche Draw-Zeit sank
leicht, die gemessene Prozess-CPU-Zeit stieg bei 100 % und 150 % leicht
an. Ein messbarer Vorteil ergab sich nicht; der Mechanismus wurde daher
vollständig zurückgenommen.

| Skalierung | Vorher Draws/Uploads/Präs. | Draw Ø | Nachher Draws/Uploads/Präs. | Draw Ø |
| --- | --- | --- | --- | --- |
| 100 % | 397 / 397 / 397 | 4,51 ms | 791 / 397 / 397 | 2,83 ms |
| 125 % | 397 / 397 / 397 | 4,88 ms | 794 / 397 / 397 | 3,62 ms |
| 150 % | 396 / 396 / 396 | 5,44 ms | 791 / 396 / 396 | 4,89 ms |

Die Intervallmediane lagen in beiden Varianten bei ca. 16,6 ms. Ein
explizites Swap-Interval wurde nicht übernommen: Bei bereits einem
Present pro Display-Tick hätte ein blockierendes Swap-Interval nur das
Risiko von Main-Thread-Stalls erhöht, ohne gemessenen Gewinn. Die
temporäre Instrumentierung wurde vollständig entfernt; es blieb keine
produktive Codeänderung aus dieser Phase zurück. Der größte sichtbare
Engpass bleibt das diskrete Pattern-Scrolling aus Phase 5.5d.4a.

### Phase 5.6a · Smooth Pattern Scrolling Foundation

Im responsiven Modern-Flat-Modus kann über die Umgebungsvariable
`SMOOTHPATTERNSCROLL=1` ein interpolierter vertikaler Pattern-Scroll
aktiviert werden; standardmäßig bleibt die Funktion aus. Classic und
Non-Flat lesen die Variable nicht.

`PatternEditorControl` besitzt einen separaten visuellen Offset in
logischen Pixeln. Beim Zeilenwechsel wird der neue `startIndex` gesetzt
und der Offset auf eine Zeilenhöhe gesetzt; er läuft über die geschätzte
Zeilendauer auf null. Dadurch bleibt die vorherige oberste Zeile zunächst
sichtbar, während die aktuelle Wiedergabezeile bereits am unteren Rand
erscheint. Die Zeilenschleife beginnt bei Bedarf eine Zeile vor
`startIndex`. Zeilennummern, Noten, Hintergründe, Cursor, Auswahl und
Wiedergabemarkierung verwenden denselben visuellen Ursprung. Der
Pattern-Inhalt wird auf den Bereich unter den Kanalüberschriften
geclippt; teilweise sichtbare Zeilen erscheinen korrekt beschnitten.

Die Interpolation nutzt `PlayerController::getPosition()` im bestehenden
DisplayLink-Takt, `getSpeed()` für die Zeilendauer und `PPGetTickCount()`
als monotone Zeitbasis. Ein neuer Zeilenwechsel setzt den Offset neu;
Stop, Follow aus, Pattern-/Order-Wechsel, Loops, Positionssprünge und
nicht-sequenzielle Zeilenschritte setzen ihn sofort zurück. Während einer
Drag-Auswahl wird der Offset eingefroren statt zurückgesetzt, damit der
Inhalt nicht unter dem Mauszeiger springt. Die Mauszeilenberechnung
verwendet den visuellen Ursprung.

Der Pattern-Editor wird während der Animation mit dem vorhandenen
DisplayLink-Takt neu gezeichnet. Die Frame-Pacing-Logik und der
Audio-Pfad blieben unverändert.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch.
Bei 100 %, 125 % und 150 % auf Retina 2× wurden folgende Werte gemessen:

| Skalierung | Pattern-Paints aus | Pattern-Paints an | Draw Ø aus/an | CPU aus/an |
| --- | --- | --- | --- | --- |
| 100 % | 71 | 399 | 3,34 / 3,31 ms | 3,94 / 4,06 s |
| 125 % | 71 | 402 | 4,20 / 4,11 ms | 4,55 / 4,70 s |
| 150 % | 71 | 403 | 5,45 / 5,41 ms | 4,99 / 5,17 s |

Die Pattern-Repaint-Rate steigt damit während des Scrollens auf den
DisplayLink-Takt; die Frame-Zeiten bleiben praktisch unverändert. Die
CPU-Zeit stieg im etwa 11,5 s langen Gesamtlauf um 0,12–0,18 s.
Bildfolgen bei 150 % zeigten den sub-Zeilen-Offset und korrekt
beschnittene Zeilen. Die Mauszeilenberechnung wurde auf den visuellen
Ursprung umgestellt. Nicht separat automatisiert geprüft wurden
Mausklick/Drag während laufender Animation, Stop, Follow-Aus, Loops,
Pattern-Wechsel und Positionssprünge; diese Pfade wurden implementiert,
aber nicht alle interaktiv vermessen. Der Offset wird auf ganze logische
Pixel gerundet; bei 100/125/150 % entspricht das 2/2,5/3 physischen
Pixeln pro Schritt. Eine echte sub-physische Positionierung bleibt offen.
Die sichtbare Settings-Auswahl und eine dauerhafte Speicherung folgen in
einer späteren Phase.

### Phase 5.6b · Pixel-Perfect Smooth Pattern Scrolling

Der visuelle Scroll-Offset wird jetzt mit doppelter Genauigkeit in logischen
Einheiten geführt und erst beim Zeichnen auf das physische Backing-Pixelraster
gerundet. `PPGraphics_ScaledBGR24` besitzt dafür einen vertikalen
`physicalOffsetY`; er verschiebt Fills, Linien, Zeichen und
FreeType-Render-Glyphen, während der Clip weiterhin in logischen
Inhaltskoordinaten fest bleibt. Die vorhandenen Glyphengrößen und der
Glyph-Cache werden unverändert weiterverwendet; es gibt keine Bitmap-
Skalierung und kein weichgezeichnetes Textbild. Bei einem 1:1-Grafikpfad
(Classic/Non-Flat sowie 1× ohne Skalierung) bleibt der bisherige logische
Fallback aktiv.

Die Zeilendauer wird nun aus dem tatsächlich gemessenen Abstand der letzten
Zeilenwechsel gebildet; die Formel aus BPM/TPB dient nur als Startwert.
Zusätzlich bildet der Player-Ticker (`getPosition(order,row,ticker)`) eine
harte Untergrenze des visuellen Fortschritts. Damit kann die Animation nicht
hinter der gemeldeten Wiedergabeposition zurückbleiben. Der Offset wird bei
jedem regulären Zeilenwechsel neu gesetzt; Stop, Follow aus, Loops,
Pattern-Wechsel, Positionssprünge und Drag-Auswahl setzen ihn zurück bzw.
frieren ihn ein. Clip und Mauszeilenberechnung verwenden weiterhin den
visuellen Ursprung.

Der inkrementelle ARM64-Release-Build lief mit maximal vier Jobs durch. Die
Messung bei 100 %, 125 %, 150 % und 175 % Retina ergab:

| Skalierung | Pattern-Paints | Draw Ø | CPU-Zeit |
| --- | --- | --- | --- |
| 100 % | 405 | 3,78 ms | 3,89 s |
| 125 % | 405 | 4,45 ms | 4,72 s |
| 150 % | 406 | 5,12 ms | 5,69 s |
| 175 % | 407 | 6,58 ms | 6,50 s |

Gegenüber Phase 5.6a blieb die Pattern-Repaint-Rate auf DisplayLink-Niveau;
die Frame-Zeiten lagen im Rahmen der Lauf-zu-Lauf-Schwankung. Die CPU-Zeit
stieg bei 150 % um ca. 0,5 s im etwa 11,5 s langen Gesamtlauf; bei 100 %
lag sie leicht niedriger. Die Offset-Protokollierung bei 150 % zeigte
physische Zwischenwerte wie 24, 21, 18, 14, 11, 7 und 3 Pixel – also keine
Vielfachen des logischen 3-Pixel-Rasters mehr. Damit sind einzelne
Backing-Pixel-Schritte möglich.

Maus-Hit-Testing und Drag-Auswahl wurden auf den doppelten Offset umgestellt,
aber nicht alle Interaktionen während laufender Animation automatisiert
vermessen. Stop, Follow-Aus, Loops, Pattern-Wechsel und Positionssprünge sind
implementiert; die manuellen Funktionstests aus 5.6a wurden nicht erneut
vollständig wiederholt. Das Present-Pacing und der Audio-Pfad blieben
unverändert. Die sichtbare Settings-Option und die dauerhafte Speicherung
stehen weiterhin aus; die Aktivierung erfolgt nur über
`SMOOTHPATTERNSCROLL=1`.

### Phase 5.6b.1 · Fix Jittering Pattern Highlight

Die aktive horizontale Wiedergabemarkierung und der blaue Follow-Cursor
werden nicht mehr mit dem gescrollten Pattern-Inhalt verschoben. Während
eines laufenden Smooth-Scrolls zeichnet `PatternEditorControl` die
Markierung am festen Zielslot: `physicalOffsetY` wird für diese Flächen
temporär auf null gesetzt, die Zeilennummern, Noten und rhythmischen
Hintergrundstreifen laufen weiterhin mit dem physischen Offset darunter.
Der Cursor wird nur dann festgehalten, wenn seine Zeile der vom Tracker
gemeldeten Follow-Zeile entspricht; eine unabhängige Cursorbewegung bleibt
dadurch normal scrollend.

Damit bleibt die Wiedergabemarkierung vertikal stabil, ohne die
Pixelgenauigkeit des Inhalts, den Retina-Glyph-Cache oder die
Ticker-Synchronisation zu verändern. Der Offset wird nach jeder festen
Fläche wieder auf den Content-Offset zurückgesetzt; doppelte Anwendung
oder Rundungsfehler entstehen nicht.

Geprüft wurden 100 %, 125 %, 150 % und 175 % Retina mit jeweils 20
aufeinanderfolgenden Frames. Die per Farbanalyse ermittelte
Highlight-Bandposition blieb in allen Frames konstant:
646 px bei 100 %, 807 px bei 125 %, 969 px bei 150 % und 1130 px bei
175 %. Smooth Scrolling deaktiviert, Classic und Non-Flat starteten ohne
Abbruch. Stop, Follow-Aus, Mausinteraktion und Pattern-Wechsel wurden
nicht in allen Kombinationen automatisiert erneut durchgespielt; die
Pfade wurden jedoch nicht verändert und die Funktionstests aus 5.6a
bleiben gültig. Frame-Zeiten und CPU wurden in dieser Nachbesserung nicht
separat neu vermessen.

### Phase 5.6c · Smooth Pattern Scrolling Settings

Smooth Pattern Scrolling ist jetzt dauerhaft unter
Config → Layout → Pattern Editor verfügbar. Die moderne Checkbox
„Smooth Pattern Scrolling“ sitzt am unteren Rand der Seite; die zweite
Row-Highlight-Zeile wurde dafür im responsiven Modern-Modus um zwei
logische Pixel nach oben gerückt. Bei 640 × 480 logischen Pixeln bleibt
die Seite vollständig sichtbar. Classic und Non-Flat erzeugen die
Checkbox nicht und behalten ihre bisherige Geometrie.

Der persistente Schlüssel ist `SMOOTHPATTERNSCROLL`. Neue Profile und
bestehende Profile ohne gespeicherten Schlüssel erhalten den Standardwert
`1`; im responsiven Modern-Desktop-Flat-Modus ist Smooth Scrolling damit
standardmäßig aktiv. Classic und Non-Flat ignorieren den Wert weiterhin.
Die Umgebungsvariable `SMOOTHPATTERNSCROLL` überschreibt beim Start den
Laufzeitwert, ohne den gespeicherten Schlüssel zu verändern.

Änderungen wirken sofort: Die Checkbox speichert den Wert und ruft
`Tracker::setSmoothPatternScrollEnabled()` auf. Beim Deaktivieren werden
Animation, Follow-Zeile und visueller Offset zurückgesetzt und das
Pattern neu gezeichnet. **Cancel** stellt den Laufzeitwert aus der
wiederhergestellten Datenbank wieder her; **Apply** und **Ok** übernehmen
den bereits gesetzten Wert ohne Neustart. Ein Neustart lädt den
gespeicherten Wert.

Geprüft wurden die Seiten bei 100 %, 150 % und 175 % Retina; die
logische Geometrie ist bei 125 % identisch. Die Checkbox war vollständig
sichtbar. Ein Klick deaktivierte sie, **Apply** speicherte
`SMOOTHPATTERNSCROLL=0`; **Cancel** nach einer Änderung ließ den
gespeicherten Wert `1` unverändert. Ein neues Profil enthielt den
Schlüssel mit Wert `1`. Die kurze Messung bei 150 % mit aktivem Default
ergab 11,51 s real, 5,11 s User-CPU und 0,30 s System-CPU; die
Einstellungsintegration selbst ändert den Renderpfad nicht.

Stop, Follow, Loops, Pattern-Wechsel, Tempoänderungen, Mausinteraktion
und Drag-Auswahl wurden in dieser Phase nicht erneut vollständig
automatisiert durchgespielt; die zugrunde liegende Implementierung aus
5.6b.1 blieb unverändert. Die Settings-Option ist noch nicht Teil der
Legacy-Konfiguration und wird nicht in Classic/Non-Flat angeboten.

### Phase 5.7 · Adaptive vertikale Pattern-Positionierung (gestrichen)

Diese Phase entfällt bewusst. Die mittige Patternbar ist Bestandteil des
klassischen Tracker-Workflows und bleibt unverändert. Es gibt keine
adaptive vertikale Positionierung des Pattern-Editors.

### Phase 5.8a · Live-Resize-Architekturanalyse

Die Analyse ist abgeschlossen. Das Layout wird derzeit durch die explizite
`inLiveResize`-Sperre in `CommitTrackerWindowSize()` erst am Ende des
Ziehens angewendet. Währenddessen bleibt `logicalSize` alt; der Viewport
wird aus dem neuen Backing und dem alten Seitenverhältnis berechnet, der
Framebuffer auf die neue Viewport-Größe gebracht und das alte Layout in
diesen Bereich skaliert. Dadurch entstehen Letterbox-Ränder und ein
gestreckter Inhalt. Die Sperre schützt vor teuren Layoutschritten:
Scrollbar-Neuaufbau, Cache-Invalidierung, Interaktionsabbruch und
Modalverschiebung pro Event.

Der empfohlene Plan sieht einen koaleszierten Live-Layout-Pfad im
DrawRect-/DisplayLink-Takt vor, getrennt vom finalen Commit, mit
wiederverwendeten Scrollbars, verzögerter Preview-Neuberechnung und
unverändertem Present-/Audio-Pfad. Live-Resize selbst wurde in 5.8b.1
noch nicht aktiviert.

### Phase 5.8b.1 · Resize-Infrastruktur

`PatternEditorControl::setSize()` und `setLocation()` besitzen jetzt
Gleichheitsprüfungen. Die vier Pattern-Editor-Scrollbars werden nicht
mehr gelöscht und neu erzeugt, sondern über eine gemeinsame
Geometrieaktualisierung wiederverwendet. `PPScrollbar` aktualisiert seine
internen Buttons ebenfalls ohne Neuerzeugung; Bar-Position, Bar-Größe,
Cursor, Auswahl und Interaktionszustand bleiben erhalten.

Die Sample-Preview unterscheidet jetzt Daten- und Geometrieänderungen:
`geometryChanged()` markiert nur die Geometrie, `finishGeometryChange()`
erzwingt am Ende eine exakte Neuberechnung. Bei gleichem Sample wird der
Peak-Cache während einer Geometrieänderung wiederverwendet und für die
Anzeige neu abgetastet; ein Sample-/Revisionswechsel invalidiert Peaks und
Maske. `maskWidth` verhindert zusätzlich, dass eine Maske mit alter Breite
bei gleicher Höhe weiterverwendet wird. Die Layout-Funktionen besitzen
bereits einen `liveResize`-Parameter; der aktive Live-Pfad bleibt gesperrt.

Der Framebuffer wurde untersucht. `resizeFramebuffer()` besitzt bereits
einen Größen-Frühausstieg; `pixelBuffer.assign()` verwendet vorhandene
Kapazität weiter. Eine weitergehende Änderung (Zeroing überspringen oder
Graphics-Objekt wiederverwenden) wäre ohne Renderer-/Sicherheitsrisiko
nicht sinnvoll und wurde deshalb nicht vorgenommen.

Bei wiederholten Fenstergrößenänderungen blieb die Zahl lebender
Scrollbars konstant bei 27; die vier Pattern-Editor-Instanzen wurden
wiederverwendet. Andere UI-Bereiche erzeugten weiterhin neun
Scrollbar-Objekte pro Resize. Die Messung erfolgte mit temporärer
Instrumentierung und wurde entfernt. 100 %, 125 %, 150 %, 175 % sowie
Classic starteten ohne Abbruch. Maus-/Auswahlverhalten und
Preview-Samplewechsel wurden nicht in allen Kombinationen automatisiert
erneut durchgespielt; dies bleibt offen. ARM64-Release-Build mit maximal
vier Jobs erfolgreich.

### Phase 5.8b.2 · Responsives Live-Resize

Die bisherige `inLiveResize`-Sperre ist durch einen koaleszierten
Live-Commit ersetzt. `CommitTrackerWindowSize(live)` berechnet die logische
Zielgröße, überspringt identische Größen und begrenzt Live-Commits auf
ca. 60 Hz. Der DrawRect-Pfad und der DisplayLink-Main-Block stoßen den
Live-Commit an; `windowDidResize:` bleibt als Fallback erhalten. Der
Final-Commit umgeht die Taktbegrenzung und führt auch dann noch die
Finalisierung aus, wenn die Endgröße bereits durch einen Live-Commit
gesetzt wurde (`desktopLiveResizeActive`). Alle Layoutänderungen laufen
auf dem Main Thread; ein Reentrancy-Guard verhindert doppelte Commits.

Der Live-Pfad überspringt Interaktions-Teardown, Kontextmenü-Schließen und
Modalverschiebung; der Final-Commit erledigt diese Schritte. Instrumenten-
und Sample-Listen, Scopes, Tab-Leiste, Pattern-Editor und Waveform-Preview
werden weiterhin dynamisch angepasst. Die Preview verwendet während des
Live-Resizes den vorhandenen Peak-Cache und tastet ihn neu ab; am Ende
erzwingt `finishGeometryChange()` die exakte Waveform.

Zusätzlich wurden die verbleibenden Scrollbar-Neuallokationen beseitigt:
`PPListBox` verwendet Background und Scrollbars wieder, `PianoControl`
erzeugt seine horizontale Scrollbar nicht mehr bei jeder Größenänderung
neu. Bei 40 synthetischen Größenänderungen blieb die Zahl lebender
Scrollbars konstant bei 27; es wurden keine neuen Scrollbars mehr
erzeugt (zuvor neun pro Resize). Die Layout-Messung bei 150 % mit 40
synthetischen Größenänderungen ergab im Mittel 2,76 ms und maximal
3,77 ms pro Commit inklusive Buffer-Paint. Das ist keine Messung eines
echten Cocoa-Live-Resizes.

100 %, 125 %, 150 %, 175 %, 200 % und Classic starteten ohne Abbruch.
Ein echtes Live-Resize per Maus konnte im automatisierten Test nicht
durchgeführt werden; die Aussagen zu flüssigem Live-Resize, echten
Frame-Zeiten, Fullscreen und modalen Dialogen während des Ziehens bleiben
deshalb offen. Ebenso wurden Mausinteraktion und Sample-Wechsel nach
mehreren Resizes nicht vollständig automatisiert geprüft. Smooth Pattern
Scrolling, Present-Pacing, Audio-Engine und XM-Dateien blieben unverändert.

### Phase 5.8b.3 · Rendering-Regression am Pattern-Header

Die fehlenden Kanalnummern und unvollständigen Channel-Header hatten eine
einzige Ursache: Mit dem Smooth-Scrolling-Clip aus Phase 5.6a wird der
Pattern-Inhalt auf den Bereich ab `getPatternRowY()` begrenzt. Die
Channel-Header und die Statuszeile wurden jedoch innerhalb der
Zeilenschleife oberhalb dieses Bereichs gezeichnet und dadurch vollständig
weggeclippt. Das war bereits vor der Scrollbar-Wiederverwendung und vor
Live-Resize latent vorhanden; die neuen Resize-Pfade machten es nur
sichtbar.

Header und Statuszeile werden jetzt einmal vor der Zeilenschleife und
außerhalb des Scroll-Clips gezeichnet. Die Zeilenschleife enthält nur noch
den scrollenden Inhalt. Dadurch erscheinen Kanalnummern, Header,
Statuszeile und Trennlinien vor, während und nach Größenänderungen
vollständig. Die Scrollbar-Wiederverwendung bleibt unverändert; ihre
Geometrie wird weiterhin ohne Neuerzeugung aktualisiert.

Geprüft wurde bei 150 % mit einem synthetischen Resize vorher/nachher:
Kanalnummern 1–8, Statuszeile und Header waren in beiden Frames sichtbar,
ohne doppelte Header-Zeichnung. 100 %, 125 %, 150 %, 175 % und Classic
starteten ohne Abbruch. Ein echtes Live-Resize per Maus konnte weiterhin
nicht automatisiert durchgeführt werden; die Prüfung bleibt offen. Die
groben Chevron-/Rahmenlinien wurden im 150-%-Frame visuell kontrolliert;
keine weiteren Rendering-Änderungen wurden vorgenommen.

### Phase 5.9a · Modern Menus & Dialogs

Modern Desktop Flat verwendet für Tracker-Menüs Mantle, Surface1 und
abgerundete AA-Rahmen. Geist Regular, abgesetzte Kürzel, Trennlinien,
Hoverflächen und gedimmte Einträge verbessern die Lesbarkeit. Dialoge
verwenden Geist Semibold, Regular und Medium mit Blue für Bestätigungen,
Red für Lösch- und Überschreibaktionen und neutralen Nebenaktionen.
Die Einstellung für moderne UI-Schrift gilt weiterhin. Native macOS-Menüs
und Datei-Dialoge verwenden AppKit. Die Datei-Dialoge übernehmen im
Modern-Desktop-Flat-Modus die dunkle Systemdarstellung.

Der native Help-Eintrag öffnet die integrierte MilkyCat-Hilfe. About zeigt
WaveCat, Slogan, Bundle-Version, Projektlink, Peter Barth, MilkyTracker-Upstream,
Copyright und GPL. Die Hilfe behält Inhalt und Kürzel. Der Tippfehler in
der Mod-Archive-Adresse, die Modland-Beschriftung und der überholte
Java-Chat-Hinweis sind korrigiert. Die öffentliche Erreichbarkeit von
https://github.com/ROYRAW/milkycat ließ sich nicht bestätigen.

Sichtbare Altbezeichnungen in Abfrage, Neustartmeldung und Farbschema-Filter
sind aktualisiert. Der MilkyTracker-Tastaturmodus bezeichnet weiterhin die
ursprüngliche Tastenbelegung. Alte Titel und Fehlermeldungen in den SDL-,
Windows- und Haiku-Ports sind identifiziert und liegen außerhalb dieses
macOS-Schritts. Die Versionskennung für den XM-Export bleibt aus
Kompatibilitätsgründen erhalten.

ARM64-Release-Build mit vier Jobs erfolgreich. Kontextmenü, Untermenü,
deaktivierte Einträge und Help bei 100 %, 125 %, 150 % und 175 % Retina
visuell geprüft, außerdem Classic, Non-Flat und Bitmap-Schrift als
Stichproben. Bei 150 % blieb Help während und nach echtem Live-Resize
sichtbar. Bei 640 × 480 logischen Pixeln wurden About, der interne
Dateibrowser, Öffnen und Speichern unter mit Cocoa sowie der rote
Zap-Bestätigungsdialog aufgerufen. Ein vorhandenes Modul wurde geladen.
Die Cocoa-Datei-Dialoge wurden per Escape abgebrochen. Start und Stopp der
Wiedergabe wurden über Transportzustand und Pattern-Position visuell
bestätigt. Vollständige Kürzelabdeckung und tatsächliches Schreiben
bleiben offen.

#### Permanentes Branding im Modern-Desktop-Flat-Header

Ein 18 Pixel hohes Mantle-Band mit einer Surface0-Trennlinie trennt das
Branding vom linken Patterns-/Order-Bereich. Darin stehen WaveCat Solid
aus `branding/icon.svg` und die unveränderten Wortmarkenpfade aus
`branding/github-readme-banner.svg` als zentrierte Einheit. Die aus den
Originalpfaden gewonnenen Deckkraftmasken erhalten Proportionen und
Buchstabenabstände und werden auf das Retina-Pixelraster abgebildet.
Das Band öffnet den bestehenden About-Dialog. Der Slogan steht weiterhin
in About.

Die „Patterns“-Beschriftung rückt von y=14 auf y=19 logische Pixel. Die
Order-Liste und ihre Bedienelemente beginnen weiterhin bei y=24. Die
gesamte Headerhöhe bleibt unverändert.

Screenshots bei 100 %, 125 %, 150 % und 175 % Retina und während echtem
Live-Resize bei 150 % bestätigen das Layout. Die verglichene
Order-Listenfläche blieb pixelgleich. Der About-Klick funktionierte in
allen vier Stufen. Classic und Non-Flat blieben ohne Branding-Band.
ARM64-Release-Build mit maximal vier Jobs erfolgreich.

#### Hauptnavigation in Modern Desktop Flat

File, Instr und Sample kombinieren zentrierte Outline-Symbole mit Geist
Medium. Die vorhandene AA-Maskenroutine rasterisiert Ordner, Klaviatur und
Wellenform auf das Retina-Pixelraster. Die Buttons nutzen Mocha Surface0
und Surface1 für Normal und Hover sowie Blue mit dunklem Inhalt für die
aktive Ansicht. Positionen, Größen, IDs und Aktionen bleiben erhalten.

Die Markierung folgt der Sichtbarkeit des Instrumenten- und Sample-Editors.
Beim nativen Öffnen-Dialog zeigt File die Auswahl, während der interne
Dateibrowser wie bisher die Hauptleiste ausblendet. Config, Help und die
Transportsteuerung behalten ihre Darstellung.

ARM64-Release-Build mit maximal vier Jobs erfolgreich. Der Wechsel zwischen
Instr, Sample und dem internen Dateibrowser wurde bei 100 %, 125 %, 150 %
und 175 % Retina geprüft, einschließlich Live-Resize bei 150 %. Classic und
Non-Flat wurden als Vergleich gestartet.

### Phase 5.9a.3 · Modernes Instrument-Piano

Im Modern Desktop Flat nutzt das Instrument-Piano Mocha Text für die
weißen Tasten, Crust für die schwarzen und Blue für gespielte Noten.
Die Tastenformen entstammen der vorhandenen Trefferkarte. Die
AA-Zeichenroutine rundet ihre Ecken ab. Sample-Zuordnungen und C-Oktaven
stehen in JetBrains Mono direkt auf den Tasten. Play, Edit und Stop verwenden Outline-Icons
aus derselben Zeichenroutine wie die Hauptnavigation. Classic und
Non-Flat behalten das bisherige Piano.

Bei breiteren Fenstern wächst nur die Piano-Zeile bis zur natürlichen
Breite von 896 logischen Pixeln für alle 96 Tasten. Die Tasten bleiben
gleich groß und die horizontale Scrollposition bleibt bis zur neuen
Scrollgrenze erhalten. Sample-Zuordnung und Noteneingabe verwenden
weiterhin die vorhandenen Ereignisse.

ARM64-Release-Build mit maximal vier Jobs erfolgreich. Bei 100 %, 125 %,
150 % und 175 % Retina wurden Play/Edit, Mausnoten, Tastaturnoten,
virtuelle CoreMIDI-Noten, Sample-Zuordnung und Scrollleisten-Drag geprüft.
Echter Live-Resize bei 100 % und 150 % geprüft. Bei 992 logischen Pixeln
Fensterbreite waren alle acht Oktaven sichtbar. Die Mapping-Tests liefen
im Arbeitsspeicher ohne Speichern des Testmoduls.

### Phase 5.9a.4 · Moderner Envelope Editor

Modern Desktop Flat zeichnet Volume in Teal und Panning in Mauve auf
einem dezenten Mocha-Raster über Crust. Die Kurven verwenden das
vorhandene Anti-Aliasing auf dem Retina-Pixelraster. Die transparente
Fläche folgt der Kurve bis zur unteren Achse. Runde Kontrollpunkte
zeigen die Auswahl in Blue. Sustain hat eine durchgehende Linie mit
Querstrich, die Loop-Grenzen sind gestrichelt und oben beziehungsweise
unten abgewinkelt.

Achsen und numerische Werte verwenden JetBrains Mono, Beschriftungen
Geist. Die Bearbeitungsbuttons nutzen Outline-Icons und die Regler eine
flache Spur. Trefferflächen, Wertebereiche und Envelope-Daten bleiben
erhalten. Classic und Non-Flat verwenden die bisherige Darstellung.

Der ARM64-Release-Build lief mit maximal vier Jobs durch. Bei 100 %, 125 %,
150 % und 175 % wurden Punkt-Drag, Sustain-Auswahl, Loop-Umschaltung,
Volume/Panning, Punktanlage, Slider und die Darstellung während eines
echten Live-Resize geprüft. Classic und Non-Flat zeigten den bisherigen
Editor. Das XM-Beispiel wurde geladen, abgespielt und gestoppt. Die
Envelope-Änderungen blieben im Speicher.

### Phase 5.9a.5 · Vollständiger Control-Header

Der linke Hauptheader wurde im Modern-Desktop-Flat-Modus neu gruppiert,
ohne die Fläche von 320 × 106 logischen Pixeln zu verändern. Branding
blieb unverändert; Classic/Non-Flat verwenden weiterhin den alten Pfad.

- Song-/Statusband: Titelbereich 118–238, F/P/W/L-Toggles 242–304,
  Peak/Time/Title-Segment 242–319. F = Follow, P = Prospective,
  W = Cursor-Wrap, L = Live-Switch; die drei Statusbuttons behalten
  ihre bisherigen Titel-/Zeit-/Peak-Seiten.
- Pattern Order: Liste 52 × 36, Action-Rail mit Extent-Menü, Add, Insert,
  Duplicate, Delete, Next/Prev sowie Song-Length/Repeat. Alle bisherigen
  IDs und Aktionen bleiben erhalten; neue Outline-Icons für Menü, Add,
  Copy, Remove, Settings und Help nutzen die vorhandene AA-Maskenpipeline.
- Numerische Zellen: vier 51 × 26-Zellen, Werte 22 × 10, Plus/Minus
  12 × 11 innerhalb der Zellgrenzen. Pattern/Rows mit 82er-Gruppen und
  `*`/`/`-Utility rechts.
- Transport: Play/Pattern/Stop/Record bei x 2/28/54/80, Follow 110–128,
  File 132–176, Instr 180–224, Sample 226–274, Config/Help 278–318.
  Keine Überlappung Follow/File.
- Config/Help mit Settings-/Help-Icon; File/Instr/Sample mit Icon + Text.

Der gelbliche/graue Auswahlbalken der Orderlist kam von der
Inaktiv-Darstellung des PPListBox: ohne Fokus und ohne `subtleStyle`
wurde `ColorGrayedOutSelection` mit 0,5 skaliert (Grau). Die Orderlist
nutzt jetzt den vorhandenen subtilen Stil mit kühler inaktiver
Surface-Auswahl; Pattern-Nummern bleiben Mauve, Positionsnummern nutzen
Subtext0. Keine warmen Farben im Mocha-Standardtheme.

Visuell geprüft bei 150 % mit einem Header-Screenshot; 100 %, 125 %,
150 %, 175 % und Classic starteten ohne Abbruch. Ein echtes Live-Resize
per Maus sowie vollständige Hitbox-/Überlappungsprüfungen aller
Order-Aktionen konnten nicht automatisiert durchgeführt werden und
bleiben offen. Keine Änderungen an Audio, XM-Dateien oder Present-Pacing.

### Phase 5.9a.5.1 · Control-Header-Politur

Das Header-Layout aus 5.9a.5 bleibt erhalten. Nachgeschärft wurden nur
Abstände, Zentrierung und Beschriftungen:

- Numerische Zellen: Wertefeld und +/-Butons haben jetzt 3–4 px Abstand,
  die beiden Schrittbuttons mindestens 2 px. Pattern und Rows verwenden
  dieselbe 22-px-Wertfläche und 12-px-Schrittbuttons wie BPM/TPB/Octave/Step.
- Action-Rail der Orderlist: Next/Prev sowie Length/Repeat haben 2 px
  Abstand; die vorhandenen Aktionen bleiben unverändert. Menü, Add, Copy,
  Remove und Settings/Help nutzen die vorhandenen Outline-Icons.
- Tooltips: `MTTrackerView` setzt beim Hover über die Order-Rail native
  macOS-Tooltips für Liste, Extent, Insert, Append, Next/Prev, Duplicate,
  Delete, Length und Repeat.
- `patterns` heißt jetzt `Patterns`.
- `Config` ersetzt `Cfg`; bei 100 % und 175 % vollständig sichtbar.
- Peak/Time/Title sind einheitliche Segmentbuttons mit neutralem
  Crust-Hintergrund und aktivem Surface-Zustand.
- Alle Labels, Werte und Icons wurden auf die bestehenden Zeilenmitten
  ausgerichtet; Branding, Farbpalette, Transport und Hauptnavigation
  blieben unverändert.

Geprüft wurden 100 %, 125 %, 150 % und 175 % Retina per Header-Screenshot
sowie Starttests; Classic startete ohne Abbruch. Ein echtes Live-Resize per
Maus, Non-Flat und die tatsächliche Tooltip-Anzeige konnten nicht
automatisiert geprüft werden; diese Punkte bleiben offen. ARM64-Release-
Build mit maximal vier Jobs erfolgreich.

### Phase 5.9a.5.2 · Unified Transport Bar

Die fünf Transportfunktionen bilden jetzt eine gemeinsame Leiste von
x 2–128 auf der bestehenden 30-px-Toolbarfläche. Ein eigener
`TransportBarBackground` zeichnet Mantle mit einem 1-px-Surface0-Rahmen
und leicht gerundeten Außenecken. Die Einzelbuttons haben keine eigenen
Rahmen mehr; Hover und aktive Zustände legen nur eine dezente
Surface0-Fläche unter das jeweilige Symbol.

Die Icons sind neue, kleinere Outline-Zeichnungen mit einheitlicher
Strichstärke: Play Song (Dreieck), Play Pattern (Dreieck + Balken), Stop
(Quadrat), Record (Kreis) und Follow (Pfeil). Die vorhandenen
`TransportIcon`-IDs und Hitboxen bleiben unverändert. Aktive Farben:
Play/Play Pattern grün, Record rot, Follow blau; inaktiv Mocha-Text.
Die Hauptnavigation ab File bleibt unverändert.

Idle- und Play-Zustand wurden bei 150 % per Screenshot geprüft; die
Leiste, der gemeinsame Hintergrund und die Outline-Icons waren korrekt
zentriert. 100 %, 125 %, 150 %, 175 % und Classic starteten ohne
Abbruch. Hover, aktive Aufnahme, Live-Resize per Maus und Non-Flat
wurden nicht automatisiert durchgespielt; diese Punkte bleiben offen.
Keine Änderungen an Audio, XM-Dateien oder Present-Pacing.

### Phase 5.9a.5.2.1 · Durchgehende Transportfläche

Die verbliebenen Einkerbungen entstanden durch die bisherige
Buttonflächenlogik: Der Transportstil zeichnete auch für aktive Buttons
eine eigene gerundete Surface0-Fläche über den gemeinsamen Hintergrund.
Besonders Follow war standardmäßig aktiv und wirkte dadurch wie ein
separater Button.

Jetzt zeichnet ausschließlich `TransportBarBackground` die eine
durchgehende Mantle-Fläche mit Surface0-Außenrahmen. Die fünf Buttons
sind im Ruhezustand vollständig transparent; nur nicht-aktive Hover-/
gedrückt-Zustände erhalten eine lokale, innenliegende Surface0-Fläche.
Aktive Zustände zeigen ausschließlich die Symbolfarbe (Playback Green,
Recording Red, Follow Blue). Der Record-Kreis wird bei aktiver Aufnahme
rot gefüllt; inaktiv bleibt er ein Outline-Kreis. Die fünf Outline-Icons
verwenden dieselbe Größe und Strichstärke.

Geprüft wurden Idle-, Play- und Record-Zustand bei 150 % per Screenshot.
Die Leiste war durchgehend, ohne innere Rahmen oder Einkerbungen; Play
war grün, Record rot gefüllt, Follow blau. 100 %, 125 %, 150 %, 175 %
und Classic starteten ohne Abbruch. Hover, Follow-Aus, Live-Resize per
Maus und Non-Flat wurden nicht automatisiert durchgespielt; diese Punkte
bleiben offen. Keine Änderungen an Audio, XM-Dateien oder Present-Pacing.

### Phase 5.9a.5.2.2 · Repaint-Fehler der Transportleiste

Die schwarzen Zwischenräume waren kein Layout- oder Farbproblem, sondern
ein Repaint-Fehler: Die Transportbuttons zeichnen im Ruhezustand bewusst
transparent. Bei einer partiellen Neuzeichnung wurde dadurch der alte
Button-/Hover-Hintergrund nicht überschrieben. Dadurch blieben dunkle
Flächen stehen; ein Hover zeichnete eine Surface0-Fläche darüber und ließ
sie scheinbar verschwinden. Beim MouseLeave blieb die Hover-Fläche
umgekehrt stehen.

Jeder Transportbutton löscht jetzt vor dem Icon seinen Innenbereich mit
der gemeinsamen Mantle-Farbe. Danach wird nur bei nicht-aktivem Hover
eine lokale, innenliegende Surface0-Fläche gezeichnet. Aktive Buttons
zeigen weiterhin ausschließlich ihre Symbolfarbe. Dadurch bleibt die
Leiste bei vollständigen und partiellen Repaints durchgehend, ohne
Einkerbungen oder stehenbleibende Hoverflächen.

Geprüft wurden Idle, Hover und MouseLeave bei 150 % per Screenshot; die
Hover-Fläche verschwand nach dem Verlassen korrekt. 100 %, 125 %, 150 %,
175 % und Classic starteten ohne Abbruch. Echtes Live-Resize per Maus und
Non-Flat wurden nicht automatisiert geprüft; diese Punkte bleiben offen.
Keine Änderungen an Audio, XM-Dateien oder Present-Pacing.

### Phase 5.9b · Moderner Sample Editor

Modern Desktop Flat zeichnet die Waveform mit Anti-Aliasing auf dem
Retina-Pixelraster. Die Mocha-Palette verwendet Crust für die Fläche,
Teal für die Waveform, Blue für Auswahl und Wiedergabeposition und
Mauve für die Loop-Grenzen. Das Raster bleibt unter der transparenten
Auswahl sichtbar. Gegenläufige Loop-Fahnen und neutrale Klammern
kennzeichnen Loop-Grenzen und Sample-Endpunkte. Bestehende Custom
Themes liefern die Farben über die entsprechenden Farbfelder.

Die Werkzeugleiste gruppiert Wiedergabe, Zoom, Zwischenablage,
Bearbeitung, Loop-Typ, Auflösung und Dateifunktionen. Die Buttons
verwenden Outline-Icons und Geist Medium, die Auswahlfelder Geist
Regular und die numerischen Felder JetBrains Mono. Bei breiteren
Fenstern wächst die Waveform samt Scrollleiste. Die Bedienelemente
bleiben auf der Mindestbreite erreichbar. Classic und Non-Flat behalten
ihre bisherige Darstellung.

Der ARM64-Release-Build lief mit vier Jobs. Bei 100 %, 125 %, 150 %
und 175 % wurden Sample-Wiedergabe, Auswahl, Zoom, Scrollen, Ändern
der Loop-Werte, Cut, Copy, Paste, Undo, Redo und die Vergrößerung per
Live-Resize geprüft. Classic und Non-Flat zeigten den bisherigen
Editor. Bei 100 % wurden 8-Bit- und 16-Bit-WAV-Dateien über den
nativen Dateidialog importiert und abgespielt. Ein leerer Sample-Slot
zeigte das Raster und den Hinweis „No sample“. Die Prüfsummen der
vorhandenen XM-Dateien blieben gleich.

### Phase 5.9b.1 · QA-Abschluss Sample Editor

Der Implementierungsstand wurde gegen Checkpoint 07 geprüft. Die
Sample-Editor-Änderungen blieben unverändert; es waren keine neuen
Codekorrekturen erforderlich.

Der vorhandene QA-Lauf bestätigte für 100 %, 125 % und 150 %
Wiedergabe, Auswahl, Zoom, Scrollen, Copy/Cut/Paste, Undo/Redo, Loop und
Live-Resize. Bei 175 % ließ sich der Sample Editor öffnen und korrekt
rendern; der vollständige externe QA-Lauf konnte nicht wiederholt werden.
Die früheren 175-%-Artefakte wurden dabei überschrieben; deshalb wird
175 % nicht als vollständig neu automatisiert bestätigt.

Die vorhandenen WAV-Fixtures zeigen den Import von 8-Bit- und
16-Bit-Dateien inklusive Wiedergabe; ein leerer Sample-Slot zeigt
„No sample“. Classic und Non-Flat starteten und zeigten den bisherigen
Editor. Die Live-Resize-Artefakte für 100–175 % stammen aus dem Lauf vor
der Unterbrechung; ein erneuter echter Mouse-Drag war nicht möglich.
Keine Audio-/XM-Änderungen, keine Git-Operationen.

### Phase 5.9c · Moderne Instrumentenparameter

Die vorhandenen Instrumentenparameter wurden geprüft: Volume, Panning,
Finetune, Fadeout, Vibspeed, Vibdepth, Vibsweep, Auto-Vibrato-Typ und
Relative Note. Es wurden keine neuen Parameter eingeführt.

- Die bestehenden flachen Instrument-Slider verwenden Crust-Fläche,
  Surface1-Track und Blue-Handle. Hover hellt Track und Handle dezent
  auf; Disabled bleibt über Overlay gedämpft.
- Numerische Werte werden weiterhin über `setHexValue`/`setValue` im
  PatternMono-Rollenfont gerendert; Beschriftungen nutzen die bestehende
  UiRegular-/Geist-Rolle.
- Die vier Auto-Vibrato-Wellenformen werden jetzt als AA-Masken
  (Sine, Square, Saw, Triangle) statt als Bitmap-Sonderzeichen gezeichnet.
  Auswahl: Blue, inaktiv Subtext0, disabled gedämpft; die Radio-
  Indikatoren sind AA-Kreise. Die vorhandenen Radio-Hitboxen bleiben
  unverändert.
- Die bestehenden Container gruppieren die Parameter weiterhin; keine
  zusätzlichen Überschriften oder Layoutverschiebungen wurden eingeführt.

Bei 175 % wurde der Instrumenteneditor geöffnet und die Parameter, Slider
und Wellenform-Icons visuell geprüft.
100 %, 125 %, 150 %, 175 %, Classic und Non-Flat starteten ohne Abbruch.
Echte Slider-/Instrumentwechsel-Interaktionen und Live-Resize per Maus
wurden nicht erneut durchgespielt; diese Punkte bleiben offen. Keine
Audio-, DSP- oder Instrumentenformat-Änderungen.

### Phase 5.9d · Moderne Einstellungen

Alle vorhandenen Config-Seiten (I/O, Layout, Fonts, Misc., Tabs) wurden
im Modern-Flat-Modus geprüft und mit den bestehenden PPUI-Komponenten
vereinheitlicht:

- Die Einstellungsfläche verwendet Mantle als Hintergrund; Slider und
  Eingaben bleiben Crust/Surface-basiert. Classic/Non-Flat behalten die
  bisherige Fläche.
- Alle Settings-Slider verwenden den flachen Instrument-Stil mit
  Surface1-Track, Blue-Handle, Hover-Aufhellung und gedämpftem Disabled-
  Zustand.
- Seitenüberschriften sind in Modern Flat nicht mehr unterstrichen,
  sondern semibold; Classic/Non-Flat behalten die Unterstreichung.
- Numerische Werte (Buffer, Mixervolume, Limiter, Spacing, Mute-Fade,
  Row-Highlights) nutzen die PatternMono-/JetBrains-Mono-Rolle.
- Radio-Gruppen verwenden die AA-Indikatoren; Buttons, Checkboxen und
  Listen bleiben bei den vorhandenen Controls.
- Abgeschnittene Labels wurden ersetzt: „Choose“ für Driver/Resampler,
  „Set“ für Volume Ramping sowie „Load module“ / „Open in new tab“ auf
  der Tabs-Seite. Keine Wertebereiche oder Persistenz geändert.

Alle Seiten wurden bei 175 % fotografiert;
100 %, 125 %, 150 %, 175 %, Classic und Non-Flat starteten ohne Abbruch.
Apply/OK/Cancel, Font-/Theme-Auswahl, UI-Scale-Wechsel und echtes
Live-Resize wurden nicht vollständig erneut durchgespielt; die zugrunde
liegenden Einstellungs- und Persistenzpfade wurden nicht verändert. Ein
erneuter externer QA-Lauf mit Maussteuerung war nicht möglich.

### Phase 5.9e · Abschließende UI-Konsistenz

Gezielte Korrekturen nach Sichtprüfung der verbleibenden Bereiche:

- **Disk Operations:** Die Überschrift verwendet im Modern-Modus keine
  Unterstreichung mehr; der Dateibrowser nutzt den subtilen Listenstil,
  damit die inaktive Auswahl kühl bleibt. Die Sortierrichtung wird statt
  der Bitmap-Zeichen `ý`/`þ` durch die vorhandenen AA-Up/Down-Icons
  dargestellt.
- **Advanced Edit / HD Recorder:** Überschriften ohne Unterstreichung im
  Modern-Modus; der Mixer-Volume-Slider des HD Recorders verwendet den
  flachen modernen Sliderstil.
- **Envelope Editor:** Der Sustain-Marker war noch gelb und wurde auf
  Blue umgestellt; keine warmen Marker mehr im Modern-Modus.
- **Einstellungen:** Die in 5.9d eingeführte Mantle-/Crust-Fläche,
  semibolden Überschriften, Mono-Werte und flachen Slider bleiben
  bestehen. Abgeschnittene Texte wurden durch „Choose“, „Set“ und
  „Open in new tab“ ersetzt.

Alle Änderungen sind auf Modern Desktop Flat begrenzt; Classic und
Non-Flat behalten die alten Pfade. 100 %, 125 %, 150 %, 175 %, Classic
und Non-Flat starteten ohne Abbruch. Die Settings-Seiten wurden bei
175 % geprüft; Disk Operations und Advanced Edit konnten nicht erneut
interaktiv geöffnet werden. Apply/OK/Cancel, Font-/Theme-Wechsel und
echtes Live-Resize per Maus bleiben als nicht erneut durchgeführte Tests
offen.
Keine Audio-, XM- oder Konfigurationsformat-Änderungen.

### Phase 6.1b · Eigenständige MilkyCat-Versionierung

Die Produkt- und Upstream-Version sind jetzt getrennt:

- MilkyCat: `0.1.0-beta.1` (SemVer-Basis `0.1.0`, Build `1`)
- MilkyTracker-Kompatibilität: `1.05.01`
- Zentrale Quelle: [CMakeLists.txt](CMakeLists.txt), generiert
  [MilkyCatVersion.h](src/tracker/MilkyCatVersion.h.in) und das bestehende
  `version.h`.
- Info.plist: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=1`.
- About zeigt `0.1.0-beta.1 (Build 1)` und getrennt
  „Based on MilkyTracker 1.05.01“.
- `milkycli --version` gibt `MilkyCat 0.1.0-beta.1 (Build 1)` aus; die
  WAV-Exportargumente bleiben unverändert.
- CPack/DMG verwenden MilkyCat, Version 0.1.0-beta.1 und Build 1; der alte
  Vendor-/Support-Eintrag wurde entfernt, keine Ersatzadresse erfunden.
- Metainfo wurde auf `org.milkycat.MilkyCat`, MilkyCat-Name und
  GitHub-Projekt-URLs umgestellt.
- `MILKYTRACKER_VERSION` bleibt `0x10501`; der XM-Tracker-Identifier
  bleibt `MilkyTracker 1.05.01`.
- Help-Handbuch bleibt als MilkyTracker Manual v1.06 mit
  Upstream-Herkunft gekennzeichnet.
- Keine automatische Build-Nummernerhöhung bei lokalen Builds.

Der ARM64-Release-Build lief mit vier Jobs. Generierter Header,
Info.plist, CLI-Ausgabe und Milestone-Strings wurden geprüft; der
MilkyCat-Start mit `milky.xm` blieb erfolgreich. Der About-Dialog wurde
im Code und über die Versionskonstanten geprüft; eine automatisierte
Fensteraufnahme war ohne externen Fensterzugriff nicht möglich. Der
Upstream-XM-Identifier und das Modulformat blieben unverändert.

### Phase 6.1d.1 · LZX-Unterstützung entfernt

Die LZX-Unterstützung wurde vollständig aus dem Build entfernt:

- `src/compression/DecompressorLZX.cpp/.h` und
  `src/compression/unlzx.cpp/.h` wurden gelöscht.
- Die CMake-Quellen und die Haiku-Jamfile-Einträge wurden entfernt.
- Es gibt keine LZX-Registrierung, keinen Descriptor `LZX Archive` und
  keine `unlzx`-Symbole mehr im ARM64-Binary.
- Der Dateibrowser holt seine Archivformate weiterhin dynamisch über
  `Decompressor`; andere Decoder wurden nicht verändert.
- Die Hilfe nennt LZX im Abschnitt „Imported and exported file
  formats“ jetzt ausdrücklich als nicht unterstützt; historische
  ChangeLog-Einträge bleiben als Historie erhalten.
- `resources/music/milky.xm` blieb unverändert.

Getestet: ARM64-Release-Build mit vier Jobs; XM-WAV-Export mit
`milkycli`; Start mit XM und einer minimalen MOD; GZIP-Archivstart;
LZX-Import über `-headless` wird mit „Failed to load module“ und
Exit-Code 1 kontrolliert abgelehnt. ZIP, LHA, UMX und PowerPacker waren
in dieser macOS-Konfiguration nicht als vollständige Fixtures verfügbar
und wurden nicht erneut getestet. Instrument-/Sample-Import über den
nativen Dateidialog blieb mangels automatisierbarem Dialog ungetestet.

### Phase 6.1d.2 · Distribution Cleanup & Repository-Strategie

Die Upstream-Demo-Songs sind aus allen Installations- und Release-Paketen
ausgeschlossen:

- `add_subdirectory(resources/music)` wurde entfernt.
- `resources/music/CMakeLists.txt` enthält keine `install()`-Regel mehr.
- `DMGSetup.scpt` positioniert keinen „Example Songs“-Ordner mehr und
  verwendet den korrekten App-Namen `MilkyCat.app`.
- Die README beschreibt, dass Release-Pakete keine Demo-Songs enthalten.
- Die XM-Dateien bleiben unverändert im Quellbaum; `milky.xm` hat vor und
  nach der Änderung denselben SHA256:
  `cc43e466bd7c7e590dd2358a6da2374a18c534a733af24c6ae4a87853b301c88`.

**Repository-Strategie (beschlossen):**

- Ein **privates** Entwicklungsrepository mit vollständiger Historie und
  allen Checkpoints.
- `ROYRAW/milkycat`: künftiges **öffentliches** Repository mit
  lizenzrechtlich bereinigtem Quellbaum und neuer Git-Historie.
- Die Trennung erfolgt erst unmittelbar vor dem öffentlichen Beta-Release.
- Erste öffentliche Version: **v0.1.0-beta.1**.
- GitHub Pages: https://royraw.github.io/milkycat/
- Eigener Homebrew-Tap.
- Vollständige Upstream-Attribution und Lizenzhinweise bleiben erhalten.
- Keine historischen oder ungeklärten Assets werden in das öffentliche
  Repository übernommen.

Getestet: ARM64-Release-Build mit vier Jobs; Installation in ein
temporäres Prefix ohne XM-Dateien oder „Example Songs“; App-Start aus
dieser Installation; XM-WAV-Export. Die DMG-Konfiguration wurde statisch
geprüft (DMG-Setup-Skript und CPack-Konfiguration); ein vollständiger
DMG-Build mit Finder-Automation wurde nicht durchgeführt. MOD-Laden,
Instrument-/Sample-Import über den nativen Dialog und das tatsächliche
DMG-Layout bleiben als nicht automatisierte Tests offen.

### Phase 6.1d.3 · Statisches FreeType

FreeType 2.15.0 wird auf macOS statisch aus dem offiziellen Upstream-Archiv
gebaut:

- Quelle: https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz
- SHA256: `93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5`
- CMake/FetchContent lädt ausschließlich in den Build-Baum; keine Archive
  oder Bibliotheken im Quellbaum.
- Deaktiviert: zlib, bzip2, libpng, Brotli, HarfBuzz und optionales macOS-HVF.
- Standardarchitektur auf macOS: `arm64`; das Deployment-Target wird aus der
  CMake-Toolchain übernommen.
- Linux und Windows behalten `find_package(Freetype)`.
- Lizenztexte werden unter `Contents/Resources/licenses` gebündelt:
  `LICENSE.TXT`, `FTL.TXT` und `README.md`.
- Build-Anweisungen und Quellenangebot:
  [docs/FREETYPE_BUILD.md](docs/FREETYPE_BUILD.md).

Getestet: clean ARM64-Release-Build mit vier Jobs, sowohl im temporären
Build-Verzeichnis als auch im Standard-Build. `otool -L` zeigt keinen
Homebrew-/FreeType-/PNG-/Brotli-/bzip2-Pfad mehr; nur System-zlib bleibt
für die bestehende GZIP-Unterstützung. Die Lizenzdateien sind im Bundle.
App-Start bei 100/125/150/175/200 %, XM- und MOD-WAV-Export erfolgreich.
Die UI inklusive Pattern-Editor wurde bei 150 % und 200 % visuell geprüft;
100/125/175 % wurden auf erfolgreichen Start geprüft. Dialoge und About
wurden nicht automatisiert geöffnet.

### Phase 6.1d.4 · Legacy-Asset-Bereinigung

Die Release-Pakete enthalten nur noch benötigte Assets:

- `docs/TiTAN.nfo` aus der Dokumentationsinstallation entfernt.
- Der leere/veraltete `resources/pictures/docicons/osx/*.icns`-Glob wurde
  aus dem macOS-Bundle entfernt; App-Icon und About-Logo kommen weiterhin
  aus `branding/`.
- `resources/reference`, `resources/music` und die übrigen
  `resources/pictures`-Bestände sind nicht im Installationsmanifest.
- `docs/ASSETS.md` dokumentiert verbleibende Assets, Herkunft, Verwendung
  und Lizenzstatus; ungeklärte Rechte sind ausdrücklich markiert.
- Der alte, noch MilkyTracker-gebrandete DMG-Hintergrund bleibt vorerst
  verdrahtet und ist in `docs/ASSETS.md` als Austausch vor dem Public Beta
  dokumentiert.
- WaveCat-Branding, Geist/JetBrains Mono mit OFL, Bitmap-Fonts, Classic-UI,
  integrierte Hilfe und Upstream-Attribution bleiben erhalten.
- `resources/music/milky.xm` blieb unverändert
  (`cc43e466bd7c7e590dd2358a6da2374a18c534a733af24c6ae4a87853b301c88`).

Getestet: ARM64-Release-Build mit vier Jobs; temporäre Installation ohne
XM-, Reference-, Picture- oder TiTAN-Dateien; Modern Flat, Classic und
Non-Flat starten; Font-Fallback mit einem temporären App-Bundle ohne
Geist/JetBrains-TTF startet; XM- und MOD-WAV-Export erfolgreich.
App-Icon und About-Logo wurden im Bundle geprüft. Die visuelle Prüfung
von About und Hilfe sowie die vollständige Classic-/Non-Flat-Darstellung
wurden nicht automatisiert durchgeführt.

### Phase 6.1d.5 · Third-Party Notices

Eine zentrale Lizenzstruktur für die spätere öffentliche Distribution wurde
angelegt:

- [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) dokumentiert kompilierte
  Komponenten, mitgelieferte Ressourcen und reinen Quellbestand.
- Berücksichtigt: MilkyTracker/GPL-3.0-or-later, MilkyPlay (BSD-3),
  FreeType 2.15.0 (FTL), zlib 1.2.12 (zlib), SynthPL (MIT), PP20
  (Public Domain), Geist/JetBrains Mono (OFL 1.1) sowie optionale
  Audio-Backends.
- Vollständige Texte liegen unter `resources/licenses`, zusätzlich die
  vorhandenen FreeType- und OFL-Texte.
- App-Bundle: `Contents/Resources/licenses` enthält COPYING, AUTHORS,
  THIRD_PARTY_NOTICES, alle Drittanbietertexte und die OFL-/FTL-Texte.
- Installationspakete erhalten `Documentation/licenses` mit denselben
  Texten; `COPYING` und `AUTHORS` bleiben unverändert.
- README verweist auf THIRD_PARTY_NOTICES.md.
- Quellenangebot und Build-Anweisungen für GPL/FTL sind dokumentiert.
- Branding-Rechte wurden in Phase 6.2b.2 separat unter CC BY 4.0
  dokumentiert. Bei Bitmap-Fonts und Handbuch bleibt die GPL-/Debian-Evidenz
  dokumentiert, ohne eine zusätzliche Freigabe zu behaupten.
- Legacy-Grafiken bleiben ausgeschlossen; der alte DMG-Hintergrund wurde in
  Phase 7.0a durch den neuen MilkyCat-Hintergrund ersetzt.

Getestet: ARM64-Release-Build mit vier Jobs; Clean-Build; temporäre
Installation; App-Start; XM-WAV-Export. App-Bundle und
Installationsmanifest enthalten die erwarteten Lizenzdateien ohne
Doppelungen in `Resources/fonts`. `COPYING` und `AUTHORS` blieben
unverändert. Keine Audio-, UI- oder Modulformat-Änderungen.

### Phase 6.0b · Gezielte Stability-Fixes

Die bestätigten P1-Befunde aus dem Stability Audit wurden behoben:

- **Pattern-Auswahl:** Der Moved-Selection-Rahmen verwendet jetzt denselben
  physikalischen Smooth-Scroll-Offset wie die Zeilen. Bei unskalierter
  Darstellung bleibt der logische Offset erhalten; keine doppelte
  Offset-Anwendung. Fixierter Cursor und Playhead bleiben unverändert.
- **Piano:** Vor dem Zeichnen der horizontalen Scrollbar wird der Clip auf
  das vollständige Control zurückgesetzt.
- **Envelope:** Dasselbe Clip-Restore gilt für die normale und die
  „No envelope“-Darstellung.
- **Sample-Editor:** Divisionen durch `getMaxWidth() - visibleWidth` wurden
  durch eine zentrale, auf 0 begrenzte Scrollbar-Positionsberechnung ersetzt;
  vollständig sichtbare Samples erzeugen keine ungültigen Positionen mehr.
  Die Berechnung von `olds` in `adjustScrollbars` ist ebenfalls gegen 0
  abgesichert.

Getestet: ARM64-Release-Build mit vier Jobs; XM- und MOD-WAV-Export
erfolgreich; `resources/music/milky.xm` unverändert.

**Backlog (nicht bearbeitet):**

- P2.1 `SamplePreviewControl::scaledPeaks` wird bei `clearCache` nicht
  geleert (nur Speicherretention).
- P2.2 fehlende Nullprüfungen für `waveform`/`values` in
  `SectionSamples::resizeWaveformWidth`.
- P2.4 Smooth-Scroll-Zustand bei manuellem Scrollen ohne Zeilenwechsel.
- P2.5 fehlende Bereichsprüfung der Piano-LUT-Suche.

Visuelle Prüfungen von Auswahlrahmen, Piano-/Envelope-Scrollbar und
Live-Resize konnten nicht automatisiert durchgeführt werden; die
entsprechenden Pfade wurden nur statisch und über den erfolgreichen Build
geprüft.

### Phase 6.0c · Abschließende Regressionstests

Clean ARM64-Release-Build mit vier Jobs erfolgreich. Versionen und Bundle
geprüft:

- `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=1`.
- `milkycli --version` → `MilkyCat 0.1.0-beta.1 (Build 1)`.
- Keine Homebrew-/FreeType-Dylib im App-Binary.
- App-Bundle und temporäre Installation enthalten die erwarteten Lizenz-
  und Asset-Dateien.

Funktionstests:

- **XM-WAV-Export:** bestanden.
- **MOD-WAV-Export:** bestanden.
- **GZIP-Import:** **fehlgeschlagen**. Die App stürzt beim Start mit einem
  GZIP-Modul in `DecompressorGZIP::decompress` → `XMFile::write` ab
  (`SIGSEGV`, EXC_BAD_ACCESS). Das ist ein **Release-Blocker** und wurde
  nicht eigenmächtig korrigiert.
- **LZX-Import:** kontrolliert abgelehnt (`Failed to load module`, Exit 1).
- **XM/MOD speichern und erneut laden:** nicht automatisierbar, daher
  nicht getestet.
- **Modul-/Instrument-/Pattern-/Sample-Datenvergleich:** nicht getestet.

UI:

- Modern Flat, Classic und Non-Flat starten erfolgreich.
- UI-Skalierung 100/125/150/175/200 % startet erfolgreich.
- Smooth Scrolling, Auswahlrahmen, Piano-/Envelope-Scrollbar,
  vollständig sichtbares Sample, Live-Resize sowie About/Hilfe konnten
  nicht visuell/funktional geprüft werden.
- Font-Fallback mit einem temporären Bundle ohne TTF-Dateien: Start
  erfolgreich.
- Konfigurationspersistenz nach Neustart: nicht getestet.

**Offener Release-Blocker:** GZIP-Import stürzt ab. Vor einem öffentlichen
Beta-Release muss `DecompressorGZIP::decompress` einen fehlgeschlagenen
`XMFile`-Open prüfen und den Fehler sauber zurückgeben.

### Phase 6.0d · GZIP-Import-Absturz behoben

**Ursache:** `System::getTempFileName()` verwendete `tmpnam()`, das auf macOS
`/var/tmp` liefert. Dieses Verzeichnis war nicht beschreibbar
(`fopen` → `Operation not permitted`). `DecompressorGZIP`
ignorierte den fehlgeschlagenen `XMFile`-Open und schrieb anschließend auf
einen null `FILE*`; der Crash-Report zeigte
`DecompressorGZIP::decompress → XMFile::write → fwrite → SIGSEGV`.

**Korrektur:**

- `getTempFileName()` verwendet jetzt `mkstemp()` im Verzeichnis aus
  `TMPDIR` (Fallback `/tmp`), prüft die atomare Anlage und entfernt den
  reservierten Pfad anschließend wieder, damit die bisherige
  „Name, noch keine Datei“-Semantik erhalten bleibt.
- `DecompressorGZIP::decompress()` prüft den erfolgreichen `XMFile`-Open
  vor dem ersten Schreibzugriff.
- Lese-, Schreib- und `gzclose`-Fehler geben sauber `false` zurück;
  `gzFile` und Puffer werden auf allen Fehlerpfaden freigegeben.
- GZIP-Unterstützung und alle anderen Decoder bleiben unverändert.

Getestet: Clean ARM64-Release-Build mit vier Jobs; XM.GZ und MOD.GZ laden
über den GUI-Start; GZIP-Start mit nicht beschreibbarem `/var/tmp` sowie
nicht existierendem `TMPDIR` fällt auf `/tmp` zurück und läuft; leere,
abgeschnittene und beschädigte GZIP-Dateien werden kontrolliert abgelehnt;
XM/MOD-WAV-Export weiterhin erfolgreich; LZX weiterhin Exit-Code 1.
`milkycli` unterstützt keine Archivdekompression; GZIP über `milkycli`
bleibt daher nicht unterstützt und wird kontrolliert abgelehnt.
`resources/music/milky.xm` blieb unverändert.

### Phase 6.2b.2 · Branding-Lizenz und Attribution

Die öffentliche Beta **v0.1.0-beta.1** bleibt das verbindliche Ziel. Es wird
keine Maintainer-Anfrage versendet. Die originalen Bitmap-Fonts, das Handbuch
und die integrierte Hilfe bleiben unverändert erhalten.

- **Branding:** `branding/LICENSE.md` lizenziert die eigenen MilkyCat-/
  WaveCat-Branding-Assets unter **CC BY 4.0**, soweit das Projekt die
  erforderlichen Rechte hält. Die KI-gestützte Erstellung mit OpenAI Codex ist
  dokumentiert; OpenAI wird weder als Lizenzgeber noch als endorsende Stelle
  bezeichnet. Keine exklusiven Urheber- oder Markenrechte werden behauptet.
- **Geist:** Die Geist-Schrift bleibt separat unter SIL OFL 1.1; die
  Branding-Lizenz relizenziert keine Font-Software.
- **BrandMask:** `src/tracker/MilkyCatBrandMask.h` ist als abgeleitete
  Branding-Ressource dokumentiert und fällt unter dieselbe CC-BY-4.0-Regel,
  soweit entsprechende Rechte bestehen.
- **GPL-/Debian-Evidenz:** Bitmap-Fonts und Handbuch/Help bleiben im Beta-
  Umfang. Upstream-Projekt und Debian behandeln sie als GPL-3+; eine
  separate Dateilizenz bzw. ausdrückliche Font-Autoren-Freigabe fehlt. Diese
  Restunsicherheit ist in `THIRD_PARTY_NOTICES.md` und `docs/ASSETS.md`
  transparent dokumentiert; es werden keine zusätzlichen Rechte behauptet.
- **Distribution:** `branding/LICENSE.md` wird in App-Bundle-
  `Contents/Resources/licenses` und in die Dokumentations-Lizenzablage
  aufgenommen.
- **Repository-Trennung:** Die Trennung in ein privates Entwicklungs-
  repository und das öffentliche, neu historisierte `ROYRAW/milkycat`
  bleibt unmittelbar vor der Veröffentlichung vorgesehen.

Keine Grafik-, Font-, Handbuch- oder Moduländerungen; kein Build
erforderlich. `resources/music/milky.xm` blieb unverändert.

### Phase 6.2b.3 · Clean Public Source Export

Ein reproduzierbarer Export für das künftige öffentliche Repository steht
bereit:

- [scripts/export-public-source.sh](scripts/export-public-source.sh)
- [docs/PUBLIC_SOURCE_EXPORT.md](docs/PUBLIC_SOURCE_EXPORT.md)

Der Export schreibt in ein neues temporäres Ziel, verweigert existierende
Ziele und Ziele innerhalb des Entwicklungsbaums und übernimmt keine
Git-Historie. Er schließt aus:

- `resources/music/` und alle Demo-XM-Dateien
- `resources/reference/`
- `docs/TiTAN.nfo`
- nicht benötigte historische `resources/pictures`-Grafiken (funktionale
  Windows-/CI-Dateien `carton.ico` und `carton.png` bleiben)
- Build-Verzeichnisse, temporäre Dateien, lokale Agent-Konfigurationen
- alte DMG-Hintergründe (`DMGBackground*`)

Der alte DMG-Hintergrund bleibt ausgeschlossen. In Phase 7.0a wurde er durch
einen neuen, aus dem MilkyCat-Branding generierten Hintergrund ersetzt; die
damalige Build-Validierung verwendete `-DBUILD_DMG=OFF`.

Erhalten bleiben vollständiger Quellcode, `COPYING`, `AUTHORS`,
`THIRD_PARTY_NOTICES.md`, `branding/LICENSE.md`, Bitmap-Fonts, Handbuch/Help,
Geist/JetBrains Mono, FreeType-Lizenztexte und das WaveCat-Branding.

Getestet: Export erzeugt 761 Dateien; zweiter Export ist inhaltsgleich;
bestehendes Ziel und Ziel innerhalb des Repos werden abgelehnt; Clean
ARM64-Release-Build mit vier Jobs aus dem Export erfolgreich; App-Start mit
externen XM/MOD-Testdateien; XM/MOD-WAV-Export erfolgreich; Lizenz- und
Branding-Dateien im Bundle geprüft. `resources/music/milky.xm` blieb
unverändert.

### Phase 6.2c · Sichere Temporärdateien

Die Temporärdatei-Verarbeitung wurde gegen TOCTOU-, Symlink- und
Berechtigungsrisiken gehärtet:

- `System::getTempFileName()` erstellt einmalig ein privates Verzeichnis mit
  `mkdtemp()` (Modus `0700`) und darin pro Datei einen atomar reservierten
  Pfad mit `mkstemp()` (Modus `0600`).
- Die reservierte Datei wird nicht mehr vor der Nutzung gelöscht; dadurch
  entfällt die bisherige Lücke zwischen Namensvergabe und erneuter
  Dateierstellung.
- `TMPDIR` bleibt primär; Fallback ist `/tmp`, danach das Home-Verzeichnis.
  Die Fallback-Kette erhält funktionierende Builds bei ungültigem oder nicht
  beschreibbarem `TMPDIR`.
- Ein `atexit`-Cleanup entfernt die privaten Dateien und das Verzeichnis bei
  normalem Programmende. Die Dateien sind für andere Benutzer nicht lesbar.
- Fehlerpfade in `Tracker::loadGenericFileType`, `Tracker::loadModule` und
  `ModuleEditor` entfernen temporäre Dateien jetzt auch bei fehlgeschlagenem
  Dekomprimieren, Speichern oder Laden.
- Windows-Verhalten und die übrigen Decoder blieben unverändert.

Getestet: Clean ARM64-Release-Build mit vier Jobs; gültige XM.GZ- und
MOD.GZ-GUI-Starts; dekodierte GZIP-Payloads bytegenau identisch mit den
Originalen; beschädigte, leere und abgeschnittene GZIP-Dateien kontrolliert
abgelehnt; ungültiges/nicht beschreibbares `TMPDIR` mit Fallback; parallele
Temporärdatei-Erstellung ohne Namenskollision; Dateimodus `0600` und
Verzeichnismodus `0700`; Cleanup nach normalem Testprozess; XM/MOD-WAV-Export
erfolgreich. Ein App-Abbruch durch Signal kann das private Verzeichnis bis zur
manuellen Bereinigung hinterlassen; es bleibt jedoch `0700` geschützt.

`resources/music/milky.xm` blieb unverändert.

### Phase 7.0a · Eigenes MilkyCat-DMG-Design

Ein eigener DMG-Hintergrund wurde aus den vorhandenen Branding-Assets
generiert:

- `scripts/generate-dmg-background.py`
- `resources/packaging/osx/MilkyCat-DMGBackground.png` (640 × 406)
- `resources/packaging/osx/MilkyCat-DMGBackground@2x.png` (1280 × 812)
- `resources/packaging/osx/MilkyCat-DMGBackground.tif` (Retina-TIFF mit
  1x/2x-Seiten via `tiffutil -cathidpicheck`)

Design: Catppuccin Crust, horizontales WaveCat-/MilkyCat-Logo, Slogan in
Geist, dezenter Pfeil, Installationshinweis, Versionszeile aus der
CMake-Projektversion. Keine Verläufe, Schatten, Texturen oder warmen Akzente.

- CPack verwendet jetzt `MilkyCat-DMGBackground.tif`.
- `DMGSetup.scpt` wurde auf 640 × 406 und die neuen Icon-Positionen
  angepasst: MilkyCat.app links, Applications rechts, beide 104 logische
  Pixel, Icons nicht im Hintergrund eingezeichnet.
- Alte `DMGBackground*`-Dateien bleiben ausgeschlossen.
- Der Public-Source-Export enthält die neuen Hintergründe und den
  `DMGSetup.scpt`, aber nicht die alten Upstream-Hintergründe.
- `docs/ASSETS.md`, `THIRD_PARTY_NOTICES.md` und
  `branding/LICENSE.md` sind aktualisiert.

Getestet: 1x/2x-PNG visuell geprüft; TIFF enthält zwei Seiten; CPack-Staging
enthält die neue `background.tif`; ein vollständiger DMG-Build/Mount scheiterte
in der Umgebung an `hdiutil`/Finder-Berechtigungen und bleibt manuell zu
prüfen. Keine Tracker-UI-, Audio- oder Moduländerungen.
`resources/music/milky.xm` blieb unverändert.

### Phase 7.0b · Standalone macOS Release Package

Die Release-Version ist auf **0.1.0-beta.1** gesetzt:

- `CFBundleShortVersionString=0.1.0`
- `CFBundleVersion=1`
- About und `milkycli --version`: `0.1.0-beta.1 (Build 1)`
- DMG-Dateiname: `MilkyCat-0.1.0-beta.1-macos-arm64.dmg`
- DMG-Volume: `MilkyCat 0.1.0-beta.1`
- Upstream-Kompatibilität bleibt `MilkyTracker 1.05.01`.

Neue Release-Automatisierung:

- `scripts/build-macos-release.sh`
- `docs/RELEASE_MACOS.md`

Der Ablauf exportiert zuerst den bereinigten Public-Source-Baum, baut daraus
ARM64 Release mit maximal vier Jobs, prüft Versionen und Lizenzen, signiert
ad-hoc mit `codesign --sign -`, verifiziert die Signatur, prüft `otool -L` auf
Homebrew-Pfade und erzeugt bei erfolgreichem CPack die DMG samt SHA256.

Ein vollständiger DMG-Build scheiterte in der Ausführungsumgebung an
`hdiutil` (`create failed - Der Vorgang ist nicht zugelassen`). Die
Build-/Signaturprüfung lief erfolgreich; der CPack-Staging-Baum wurde erzeugt.
Vollständige manuelle Terminal-Befehle stehen in
[docs/RELEASE_MACOS.md](docs/RELEASE_MACOS.md). Es wird keine
Developer-ID-Signatur, keine Notarisierung und keine Gatekeeper-Deaktivierung
behauptet oder empfohlen.

Getestet: Release-Skript mit `--no-dmg` erfolgreich; Clean ARM64-Build aus dem
Public-Source-Export; Ad-hoc-Signatur und `codesign --verify`; `otool` ohne
Homebrew-Pfade; App-Start; XM/MOD-WAV-Export; Bundles enthalten alle
Lizenzdateien; Versionskonsistenz. `resources/music/milky.xm` blieb
unverändert.

### Phase 7.0c · Homebrew-Cask-Vorbereitung

Ein lokaler Homebrew-Cask wurde aus dem tatsächlich erzeugten Release-DMG
vorbereitet:

- `Casks/milkycat.rb`
- Generator: `scripts/generate-homebrew-cask.sh`
- Anleitung: `docs/HOMEBREW_CASK.md`

Cask-Daten:

- Name: `milkycat`
- Version: `0.1.0-beta.1`
- Architektur: ausschließlich Apple Silicon (`depends_on arch: :arm64`)
- Homepage: https://royraw.github.io/milkycat/
- Download: geplante GitHub-Release-URL unter `ROYRAW/milkycat`
- SHA256: aus `dist/MilkyCat-0.1.0-beta.1-macos-arm64.dmg` berechnet:
  `7ceb3c7299d4a185086fa1cef9d83ce0722bb03544ca19cfba0acfb967b7d92d`
- Installation nach `/Applications` via `app "MilkyCat.app"`.
- Keine Homebrew-Laufzeitabhängigkeiten.
- Kein `zap`: persönliche Einstellungen, Autosaves und Musikprojekte werden
  beim Deinstallieren nicht automatisch entfernt.
- Keine Gatekeeper-Umgehung.

Das geplante Tap-Repository `ROYRAW/homebrew-tap` und die öffentliche
Download-URL existieren noch nicht. Der Cask ist daher nur lokal vorbereitet;
`brew install` ist erst nach Veröffentlichung des GitHub-Releases möglich.
Online-`brew audit`/`brew style` konnten wegen fehlender Schreibrechte im
Homebrew-Prefix nicht ausgeführt werden; die Ruby-Syntax wurde mit
`ruby -c` geprüft. Das Release-DMG selbst, seine SHA256-Datei, der gemountete
`MilkyCat.app`-Inhalt (Version 0.1.0, Build 1) und die Ad-hoc-Signatur wurden
verifiziert. `resources/music/milky.xm` blieb unverändert.

### Phase 7.1 · Professionelles GitHub-README

Das README wurde als englischsprachige Produktpräsentation neu gestaltet:

- Originaler WaveCat-Banner aus `branding/github-readme-banner.png`.
- Slogan „Classic tracking. Modern feeling.“
- Vier dezente Badges: Version, macOS, Apple Silicon, GPL-Lizenz.
- Produktbeschreibung, grosser Haupt-Screenshot und Feature-Liste.
- Screenshot-Galerie mit echten MilkyCat-Aufnahmen aus dem Sample-Editor.
- Download-/Installationsabschnitt mit klarer Kennzeichnung, dass
  `v0.1.0-beta.1` noch nicht veröffentlicht ist.
- Homebrew-Abschnitt mit geplantem `ROYRAW/homebrew-tap` und Cask-Befehlen.
- Belegbare Systemanforderungen ohne erfundene Minimalversion.
- Build-from-source-, Release-Script- und Public-Export-Verweise.
- Beta-Status, Ad-hoc-Signierung, fehlende Notarisierung und Gatekeeper-Hinweis.
- Roadmap-, Credits- und Lizenzabschnitt mit Upstream-Attribution.

Screenshots unter `docs/screenshots/`:

- `main.png` — Workspace, Pattern-Editor und Sample-Preview.
- `sample-editor.png` — Sample-Auswahl und Waveform.
- `sample-zoom.png` — Waveform bei 150 % UI-Skalierung.

Die Public-Source-Export-Regeln nehmen die drei Screenshots und die
README-/Release-Dokumente auf; `dist/` bleibt ausgeschlossen.

Keine Tracker-, Audio- oder Moduländerungen. `resources/music/milky.xm` blieb
unverändert.

### Phase 7.2a · Offizielle Produktwebsite

Unter `website/` steht eine eigenständige, englischsprachige Produktseite:

- `index.html`, `styles.css`, `script.js`
- lokale Geist-/JetBrains-Mono-Schriften inklusive OFL-Lizenzen
- lokales Favicon und WaveCat-Logo
- echte MilkyCat-Screenshots aus `docs/screenshots/`
- Catppuccin-Mocha-Design ohne Verläufe, Glassmorphism oder generische
  KI-Optik
- semantisches HTML, responsives Layout, `prefers-reduced-motion`
- SEO-/Open-Graph-Metadaten, keine Tracker, Cookies, Werbung oder CDNs

Inhalte: Hero mit Slogan, Feature-Übersicht, Screenshot-Galerie, Download-/
Homebrew-Abschnitt, Systemanforderungen, Beta-Hinweise, FAQ inklusive
Gatekeeper, Credits/Lizenz und Footer. Der Download ist als „not yet
available“ gekennzeichnet; Ad-hoc-Signierung und fehlende Notarisierung sind
transparent dokumentiert.

Der Public-Source-Export enthält die Website inklusive Schrift- und
Bilddateien. Getestet wurden lokale Asset-Pfade, HTML-/JavaScript-Syntax und
der Export (789 Dateien). Eine automatisierte visuelle Prüfung bei
1440/1024/768/390 px war nicht möglich. Die Website ist lokal
fertiggestellt; ein GitHub-Pages-Deployment erfolgt nicht.

`resources/music/milky.xm` blieb unverändert.

### Phase 7.2a.1 · Website-Design-Politur

Die Produktwebsite wurde ohne Redesign verfeinert:

- Hero-WaveCat-Logo auf 100 px vergrössert.
- Vertikale Abstände moderat reduziert; Lesbarkeit von Headlines und
  Fliesstext beibehalten.
- Feature-Übersicht typografisch strukturiert (deutlichere Titel, ruhigere
  Beschreibungen).
- Download-CTA als grosser Primär-Button hervorgehoben.
- Dezentes WaveCat-Logo im Footer ergänzt.
- Catppuccin Mocha und die minimalistische Gestaltung bleiben erhalten; keine
  neuen Karten, Verläufe oder Animationen.

Screenshots:

- Haupt-Screenshot: echter Pattern Editor mit gefülltem Pattern
  (`pattern-editor.png`, 2559 × 1905).
- Galerie mit drei unterschiedlichen echten Aufnahmen:
  - `pattern-editor.png`
  - `instrument-editor.png` (1920 × 1440)
  - `sample-editor.png` (1280 × 1024)

Keine künstlichen Bilder erzeugt. Die alte Website-Kopie von `main.png` und
`sample-zoom.png` wurde entfernt. Der Public-Source-Export enthält genau die
drei Editor-Screenshots. Export: 788 Dateien.

Eine automatisierte visuelle Responsive-Prüfung bei 1440/1024/768/390 px war
weiterhin nicht möglich. `resources/music/milky.xm` blieb unverändert.

### Phase 7.2b · Website-QA und GitHub-Pages-Vorbereitung

Die statische Website wurde technisch geprüft und für GitHub Pages
vorbereitet:

- HTML-Struktur, lokale Links, Bilder, Fonts und CSS-Fontpfade geprüft.
- Alle Bilder besitzen Alt-Texte; der Haupt-Screenshot lädt eager, die drei
  Galerie-Screenshots verwenden `loading="lazy"`.
- FAQ besteht aus semantischen `<details>`-Elementen; die mobile Navigation
  verwendet einen zugänglichen Toggle mit `aria-expanded` und
  `aria-controls`; Fokusindikatoren wurden ergänzt.
- Keine externen Tracker, CDNs, Analytics, Cookies oder Werbung.
- SEO-/Open-Graph-Metadaten verwenden absolute URLs unter
  `https://royraw.github.io/milkycat/`; lokale Assets bleiben relative Pfade.
- `website/.nojekyll`, `website/robots.txt` und `website/sitemap.xml`
  ergänzt.
- `.github/workflows/pages.yml` deployt ausschließlich `website/` über
  `actions/upload-pages-artifact` und `actions/deploy-pages`.
- Deployment-Anleitung: [docs/WEBSITE_DEPLOY.md](docs/WEBSITE_DEPLOY.md).

Der Workflow wird nicht ausgelöst und kein Pages-Deployment durchgeführt.
Download-/Homebrew-Hinweise bleiben bis zur öffentlichen Veröffentlichung als
„not yet available“ markiert; die Launch-Checkliste dokumentiert die später
nötigen Aktualisierungen.

Website-Assets: ca. 1,3 MB gesamt; Galerie-Screenshots lazy, Haupt-Screenshot
eager. Ein visueller Responsive-Test bei 1440/1024/768/390 px war weiterhin
nicht automatisierbar.

Public-Source-Export enthält Website, Workflow, Robots/Sitemap und
Deployment-Dokumentation. `resources/music/milky.xm` blieb unverändert.

### Phase 7.3b · macOS-Backward-Compatibility (Deployment-Target)

Das Release setzt jetzt standardmäßig `CMAKE_OSX_DEPLOYMENT_TARGET=11.0`
(macOS Big Sur) auf Apple Silicon. Ein ausdrücklich übergebenes
`-DCMAKE_OSX_DEPLOYMENT_TARGET=…` wird weiterhin respektiert. Die
Architektur bleibt arm64.

- `CMakeLists.txt` setzt den Default vor `project()`, sodass auch die
  FreeType- und übrigen statischen Bibliotheken mit demselben Ziel
  kompiliert werden. Der frühere SDK-Default (macOS 27.2) entfällt.
- `Info.plist.in` schreibt `LSMinimumSystemVersion` aus demselben Wert.
- Ein neuer Clean Release-Build aus dem bereinigten Public-Source-Export
  lief mit vier parallelen Jobs. `vtool -show-build` und
  `otool -l … LC_BUILD_VERSION` bestätigen für App und `milkycli`
  `minos 11.0` (SDK 27.2, arm64). `LSMinimumSystemVersion` ist `11.0`.
- Ad-hoc-Signatur und Signaturprüfung, `otool -L` ohne
  Homebrew-/FreeType-Dylib sowie die Lizenzressourcen wurden geprüft.
  Version bleibt `0.1.0-beta.1` (`CFBundleShortVersionString=0.1.0`,
  `CFBundleVersion=1`, CLI `MilkyCat 0.1.0-beta.1 (Build 1)`).
- Neues DMG: `MilkyCat-0.1.0-beta.1-macos-arm64.dmg`,
  SHA256 `48ff1e12a660ce7a3baf2badafcd3916d6d01cfc23042ebfb07db5a70e3258a8`.
  Der Cask wurde mit genau dieser Prüfsumme neu erzeugt. Das zuvor getestete
  DMG (macOS-27.2-Minimum, SHA256 `7ceb3c72…`) liegt unverändert unter
  `dist/previous-27.2/`.
- `hdiutil create` war in der Ausführungsumgebung blockiert; das DMG wurde
  aus dem CPack-Staging mit `diskutil` erzeugt. Die manuellen Befehle stehen
  in [docs/RELEASE_MACOS.md](docs/RELEASE_MACOS.md).

Getestet: App-Start (ohne Datei, mit XM, mit XM.GZ und mit beschädigtem
GZIP) ohne Absturz; XM- und MOD-WAV-Export über die neue `milkycli`;
GZIP-Dekompression bytegenau für ein gültiges XM.GZ und kontrollierte
Ablehnung einer abgeschnittenen Datei; Versionskonsistenz; Lizenzdateien;
DMG-Mount und Signaturprüfung. Die tatsächliche Ausführung auf macOS 11.0
wurde nicht getestet; das Release wurde auf macOS 27.3 gebaut und geprüft.
Bis Version 26.x gilt die Kompatibilität als konfiguriert, aber nicht
verifiziert. Keine Audio-, UI- oder Modulformat-Änderungen;
`resources/music/milky.xm` blieb unverändert.

## Phase 6: Sample-Darstellung verbessern

### Arbeiten

- Wellenform, Nulllinie, Auswahl, Wiedergabemarker und Loop-Grenzen mit
  semantischen Farben trennen.
- Hart codierte Farben in der Zeichenroutine reduzieren.
- Zoom- und Scrollzustand klarer darstellen.
- Zeichenleistung bei langen Samples vergleichen.

### Fertig, wenn

- Auswahl und Loop-Punkte auch im Dark Theme eindeutig sichtbar sind.
- Sample-Bearbeitung und Koordinatenzuordnung unverändert funktionieren.
- Scrollen, Zoomen und Zeichnen mindestens so flüssig wie zuvor bleiben.

## Phase 7: Icons und Detailpolitur

### Arbeiten

- Unklare Symbole inventarisieren und nur dort ersetzen, wo ein Icon einen
  echten Verständlichkeitsgewinn bringt.
- Einen kleinen, konsistenten und lizenzrechtlich dokumentierten Satz nutzen.
- Icons bei einfacher und zweifacher Skalierung sowie in allen Zuständen prüfen.
- Beschriftungen erhalten, bis Ersatzsymbole eindeutig getestet sind.

### Fertig, wenn

- Symbole verständlich und scharf dargestellt werden.
- Herkunft und Lizenz aller neuen Assets dokumentiert sind.
- Keine neue Laufzeitabhängigkeit erforderlich ist.

## Phase 8: Gesamtprüfung

### Arbeiten

- Vollständigen Apple-Silicon-Build ausführen und Anwendung starten.
- Repräsentative Module laden, bearbeiten, abspielen und speichern.
- Hauptansichten und Dialoge mit den Referenzbildern vergleichen.
- Kontrast, Tastaturbedienung, Performance und Lizenzhinweise prüfen.

### Fertig, wenn

- Keine kritischen Darstellungs- oder Bedienfehler offen sind.
- Audio, Dateiformate und Tracker-Verhalten dem Ausgangszustand entsprechen.
- Jede sichtbare Änderung einem kleinen, geprüften Roadmap-Schritt zugeordnet
  ist.

## Langfristige Veröffentlichungsziele

- MilkyCat in einem öffentlichen GitHub-Repository pflegen.
- Release-Builds automatisieren und die erzeugten Pakete über GitHub Releases
  bereitstellen.
- Ein DMG für macOS auf Apple Silicon (arm64) anbieten.
- Einen eigenen Homebrew Tap mit einem MilkyCat-Cask bereitstellen.
- Veröffentlichungen mit kostenlosem Ad-hoc-Code-Signing signieren.
- Den Veröffentlichungsprozess ohne kostenpflichtige Apple-Developer-
  Mitgliedschaft betreiben.

## Empfohlener Einstieg

Das Catppuccin-Farbprofil ist der sicherste erste sichtbare Schritt, weil
Farben bereits zentral gespeichert und über die Einstellungen verteilt werden.
Danach folgen Buttons und andere gemeinsame Controls. Typografie, echte
Retina-Optimierung, Kanalakzente und größere Layoutänderungen kommen später,
weil feste Schriftmetriken und Pixelpositionen dort das Fehlerrisiko erhöhen.
