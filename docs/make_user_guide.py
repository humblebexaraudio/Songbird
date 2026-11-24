#!/usr/bin/env python3
"""Builds docs/Songbird User Guide.pdf (needs: pip install reportlab pillow)."""
import io
import os

from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import letter
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import inch
from reportlab.platypus import (Image, KeepTogether, PageBreak, Paragraph, SimpleDocTemplate, Spacer, Table,
                                TableStyle)

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, "images")

# Humble Bexar bear head icon, centred at the top of the cover page (Humble-Bexar-Logo-Options.md)
BEAR_ICON = os.path.join(os.path.dirname(HERE), "Resources", "logo", "humble-bexar-bear-head-icon.png")
OUT = os.path.join(HERE, "Songbird User Guide.pdf")
VERSION = "1.1.0"

AMBER = colors.HexColor("#C9861E")
INK = colors.HexColor("#1E2024")
GREY = colors.HexColor("#5B6068")
LIGHT = colors.HexColor("#F3F1EC")

ss = getSampleStyleSheet()
H1 = ParagraphStyle("H1", parent=ss["Heading1"], fontName="Helvetica-Bold", fontSize=20, textColor=INK, spaceBefore=6, spaceAfter=10)
H2 = ParagraphStyle("H2", parent=ss["Heading2"], fontName="Helvetica-Bold", fontSize=13.5, textColor=AMBER, spaceBefore=12, spaceAfter=6)
BODY = ParagraphStyle("Body", parent=ss["BodyText"], fontName="Helvetica", fontSize=10.5, leading=15, textColor=INK, spaceAfter=6)
SMALL = ParagraphStyle("Small", parent=BODY, fontSize=9, leading=12, textColor=GREY)
CELL = ParagraphStyle("Cell", parent=BODY, fontSize=9.5, leading=13, spaceAfter=0)
CELLB = ParagraphStyle("CellB", parent=CELL, fontName="Helvetica-Bold")
BUL = ParagraphStyle("Bul", parent=BODY, leftIndent=14, bulletIndent=2, spaceAfter=3)
CAP = ParagraphStyle("Cap", parent=SMALL, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10)


def img(name, width):
    """Embeds a screenshot as JPEG to keep the PDF small."""
    im = PILImage.open(os.path.join(IMG, name)).convert("RGB")
    buf = io.BytesIO()
    im.save(buf, "JPEG", quality=88)
    buf.seek(0)
    w, h = im.size
    return Image(buf, width=width, height=width * h / w)


def p(t, st=BODY):
    return Paragraph(t, st)


def bullets(items):
    return [Paragraph(i, BUL, bulletText="\u2022") for i in items]


def table(rows, widths, header=True, compact=False):
    data = [[Paragraph(c, CELLB if (header and r == 0) or (ci == 0) else CELL) for ci, c in enumerate(row)]
            for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    style = [("VALIGN", (0, 0), (-1, -1), "TOP"),
             ("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#CFCAC0")),
             ("LEFTPADDING", (0, 0), (-1, -1), 6), ("RIGHTPADDING", (0, 0), (-1, -1), 6),
             ("TOPPADDING", (0, 0), (-1, -1), 2 if compact else 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 2 if compact else 4)]
    if header:
        style += [("BACKGROUND", (0, 0), (-1, 0), LIGHT)]
    t.setStyle(TableStyle(style))
    return t


def on_page(c, doc):
    c.saveState()
    c.setFont("Helvetica", 8.5)
    c.setFillColor(GREY)
    if doc.page > 1:
        c.drawString(0.8 * inch, 0.55 * inch, "Songbird User Guide  \u00b7  Humble Bexar Audio")
        c.drawRightString(letter[0] - 0.8 * inch, 0.55 * inch, str(doc.page))
        c.setStrokeColor(AMBER)
        c.setLineWidth(0.6)
        c.line(0.8 * inch, letter[1] - 0.6 * inch, letter[0] - 0.8 * inch, letter[1] - 0.6 * inch)
    c.restoreState()


def build():
    W = letter[0] - 1.6 * inch
    s = []

    # ---- Cover
    s += [Image(BEAR_ICON, width=1.05 * inch, height=1.05 * inch), Spacer(1, 0.1 * inch),
          p("<font size=30><b>SONGBIRD</b></font>", ParagraphStyle("t", parent=H1, fontSize=30, leading=36)),
          p("<font color='#C9861E'><b>Vocal polish</b></font> \u00b7 pitch correction, vibrato, tone and space", BODY),
          p("User Guide \u00b7 version %s \u00b7 Humble Bexar Audio" % VERSION, SMALL),
          Spacer(1, 0.25 * inch), img("silver.png", W), Spacer(1, 0.2 * inch),
          p("Songbird is a one-stop plug-in for a lead vocal. It pulls every note onto pitch, can add a steady, "
            "trained-sounding vibrato to held notes, evens out loud and soft words, shapes the tone and puts the "
            "voice in a polished space. Put it on a vocal, set the key (or press <b>LEARN</b>), and most of the "
            "work is done."),
          p("AU, VST3 and standalone for macOS (Apple Silicon and Intel) \u00b7 VST3 and standalone for "
            "Windows 10/11 (64-bit) \u00b7 AUv3 and app for iPhone and iPad (iOS / iPadOS 12 or later).", SMALL),
          PageBreak()]

    # ---- Contents
    s += [p("Contents", H1)]
    toc = ["1. What Songbird does", "2. Installing", "3. Loading Songbird in your DAW", "4. Quick start",
           "5. The panel", "6. Controls", "7. Faceplate finishes", "8. Starting settings",
           "9. Getting the best results", "10. Troubleshooting", "11. Uninstalling", "12. Specifications"]
    s += bullets(toc) + [PageBreak()]

    # ---- 1
    s += [p("1. What Songbird does", H1),
          p("Songbird works on a vocal in three sections, in this order:"),
          table([["Section", "What it does"],
                 ["TUNE", "Finds the pitch of each note as it's sung and moves it onto the nearest note of your key. "
                          "The shift keeps the singer's own vowel sound and character (the formants stay where they are), "
                          "so it doesn't sound like a sped-up tape. It can also add vibrato to held notes."],
                 ["VOICE", "SMOOTH evens out the level so quiet words aren't lost and loud ones don't jump out. "
                           "WARMTH adds body and a little saturation and clears low-mid mud, PRESENCE brings the "
                           "voice forward, and AIR adds sheen on top. A fixed 75 Hz low cut removes rumble."],
                 ["STAGE", "DOUBLE adds two slightly delayed, slightly detuned copies left and right, so the voice "
                           "sounds thicker and wider. SPACE adds a smooth plate reverb."]],
                [1.1 * inch, W - 1.1 * inch]),
          Spacer(1, 8),
          p("<b>What it can't do.</b> Songbird fixes pitch, steadiness, level and tone, which covers most of what "
            "makes a vocal sound amateur. It can't fix timing, diction or a weak take, and if a singer lands on the "
            "wrong note it will tune them confidently to that wrong note. The better the take you give it, the "
            "better the result.", BODY),
          p("<b>Latency.</b> To hear each note before correcting it, Songbird delays the audio by about 34 ms. "
            "It tells your DAW, which lines the vocal back up on playback automatically. When recording, monitor "
            "the singer without Songbird (or with it switched off) so they don't hear the delay.", BODY),
          PageBreak()]

    # ---- 2 Installing
    s += [p("2. Installing", H1),
          p("macOS", H2),
          *bullets(["Double-click <b>Songbird-%s-macOS.pkg</b> and follow the steps. <b>Customize</b> lets you choose "
                    "the AU, VST3 and user guide separately." % VERSION,
                    "If macOS says it can't check the installer, Control-click it and choose <b>Open</b>, or go to "
                    "<b>System Settings \u203a Privacy &amp; Security</b> (<b>System Preferences \u203a Security &amp; Privacy</b> "
                    "on macOS 12) and click <b>Open Anyway</b>.",
                    "It installs for all users: the AU in <font face='Courier'>/Library/Audio/Plug-Ins/Components</font>, "
                    "the VST3 in <font face='Courier'>/Library/Audio/Plug-Ins/VST3</font>, and this guide in "
                    "<font face='Courier'>/Applications/Humble Bexar Audio</font>.",
                    "Runs on Apple Silicon and Intel Macs (built for macOS 10.13 and later; Apple Silicon Macs start at macOS 11)."]),
          p("Windows", H2),
          *bullets(["Run <b>Songbird-%s-Windows-Setup.exe</b>. If SmartScreen warns, click <b>More info \u203a Run anyway</b>." % VERSION,
                    "It installs the VST3 in <font face='Courier'>C:\\Program Files\\Common Files\\VST3</font>, the "
                    "standalone app and this guide in <font face='Courier'>C:\\Program Files\\Humble Bexar Audio\\Songbird</font>, "
                    "and adds Start menu shortcuts and an uninstaller.",
                    "Requires 64-bit Windows 10 or 11."]),
          p("iPhone and iPad", H2),
          *bullets(["Install the Songbird app from TestFlight or the App Store (or from Xcode if you build it yourself).",
                    "Open Songbird once. Then add it as an effect in GarageBand, Logic Pro for iPad, AUM, Cubasis or any "
                    "AUv3 host: <b>Audio Units \u203a Humble Bexar Audio \u203a Songbird</b>.",
                    "The standalone app can run your microphone through Songbird; allow microphone access when asked "
                    "and use headphones to avoid feedback.",
                    "Requires iOS / iPadOS 12 or later."]),
          PageBreak()]

    # ---- 3 DAWs
    s += [p("3. Loading Songbird in your DAW", H1),
          table([["DAW", "Where to find it"],
                 ["Logic Pro (Mac)", "Audio FX slot \u203a Audio Units \u203a Humble Bexar Audio \u203a Songbird. Choose the "
                                     "Mono \u2192 Stereo version on a mono vocal so DOUBLE and SPACE can spread out. If it's "
                                     "missing: Logic Pro \u203a Settings \u203a Plug-in Manager \u203a Reset &amp; Rescan Selection."],
                 ["GarageBand (Mac/iOS)", "Plug-ins \u203a Audio Units \u203a Humble Bexar Audio \u203a Songbird."],
                 ["Ableton Live", "Browser \u203a Plug-Ins \u203a VST3 (or Audio Units) \u203a Humble Bexar Audio. Turn on "
                                  "<b>Use VST3 Plug-In System Folders</b> in Settings \u203a Plug-Ins if needed."],
                 ["Pro Tools", "Pro Tools needs AAX, which Songbird 1.0 doesn't include yet."],
                 ["Cubase / Nuendo", "Insert slot \u203a Vocals (or Humble Bexar Audio) \u203a Songbird."],
                 ["Studio One", "Browser \u203a Effects \u203a Humble Bexar Audio \u203a Songbird."],
                 ["Reaper", "FX \u203a VST3 (or AU) \u203a Songbird (Humble Bexar Audio). Press F5 in the FX browser to rescan."],
                 ["FL Studio", "Options \u203a Manage plugins \u203a Find plugins, then add Songbird to a mixer insert."],
                 ["Bitwig", "Device browser \u203a Humble Bexar Audio \u203a Songbird."]],
                [1.5 * inch, W - 1.5 * inch]),
          Spacer(1, 8),
          p("Put Songbird <b>first</b> on the vocal track, before other effects. Pitch detection works best on the "
            "dry voice, before reverbs, delays or doublers."),
          PageBreak()]

    # ---- 4 Quick start
    s += [p("4. Quick start", H1),
          *bullets(["<b>Insert Songbird</b> first on the lead vocal.",
                    "<b>Set the key.</b> If you know it, choose <b>KEY</b> and <b>SCALE</b> (click the arrows, or click the "
                    "name for a list). If not, press <b>LEARN</b>, play 10\u201330 seconds of the vocal (a verse and a "
                    "chorus is ideal), then press <b>STOP</b>. Songbird sets the key and scale for you. Still unsure? "
                    "Leave SCALE on <b>CHROMATIC</b>: every note snaps to the nearest semitone.",
                    "<b>Set CORRECTION.</b> Start around 50\u201360 %. Raise it until the sour notes are gone; stop "
                    "before it sounds stiff. 80\u2013100 % is the hard, obvious effect.",
                    "<b>Add HUMANIZE</b> (30\u201360 %) so long notes keep their natural life.",
                    "<b>Add VIBRATO</b> to taste if held notes sound flat and lifeless.",
                    "<b>Shape the voice</b> with SMOOTH, WARMTH, PRESENCE and AIR, then add DOUBLE and SPACE.",
                    "<b>Match levels</b> with LEVEL, and compare with each section's ON button."]),
          Spacer(1, 6),
          p("Watch the screen while you play: the <b>grey</b> line is what was sung and the <b>amber</b> line is what "
            "comes out. Where they sit apart, Songbird is pulling the note in."),
          PageBreak()]

    # ---- 5 Panel
    s += [p("5. The panel", H1), img("silver.png", W * 0.8), p("Songbird, Silver finish.", CAP),
          table([["Area", "What it shows"],
                 ["Pitch screen", "The last 6 seconds. Horizontal lines are notes; the notes of your key are brighter "
                                  "and labelled, and the key's root is amber. Grey = sung pitch, amber = corrected "
                                  "output. The green line at the bottom shows what it's tuning to, Learn's progress and "
                                  "Learn's result."],
                 ["NOTE readout", "The note Songbird is tuning to, and how far the singer was from it in cents "
                                  "(100 cents = one semitone). The 21-segment meter shows the same: green in the "
                                  "middle means in tune, each segment is 5 cents."],
                 ["KEY / SCALE", "The key and scale Songbird tunes to."],
                 ["LEARN", "Listens to the vocal and sets KEY and SCALE. The green LED blinks while it listens."],
                 ["Knobs", "Drag up or down. Double-click to reset. Click the amber number to type a value."],
                 ["ON buttons", "Switch each section in or out with a smooth fade. Red = TUNE, blue = VOICE, amber = STAGE."],
                 ["SMOOTHING meter", "How much SMOOTH is turning loud words down (up to 12 dB)."],
                 ["FINISH", "Eight small round finish swatches, bottom left."],
                 ["? INSTRUCTIONS", "Opens the quick start on the faceplate. Click anywhere to close it."]],
                [1.4 * inch, W - 1.4 * inch]),
          Spacer(1, 6),
          p("<b>Resizing:</b> drag the bottom-right corner. The panel scales from half to double size (1040 \u00d7 620 "
            "at 100 %) and keeps its proportions."),
          PageBreak()]

    # ---- 6 Controls
    s += [p("6. Controls", H1),
          table([["Control", "Range", "What it does"],
                 ["KEY", "C to B", "The key's root note."],
                 ["SCALE", "Chromatic, Major, Minor, Major Pentatonic, Minor Pentatonic",
                  "Which notes are allowed. Chromatic allows all twelve. Major and Minor allow seven. The pentatonic "
                  "scales allow only five, which forces simple melodies into place but can pull a passing note to the "
                  "wrong one."],
                 ["LEARN / STOP", "button", "Press, play 10\u201330 s of singing, press again. Learn needs at least 3 s of "
                  "clear singing and stops by itself after 60 s. If the result says LOW CONFIDENCE, check it by ear. "
                  "Learn chooses between major and minor; switch to a pentatonic scale yourself if you want one."],
                 ["CORRECTION", "0\u2013100 %", "How hard and how fast notes are pulled onto pitch. 0 % leaves pitch "
                  "alone. Around 30 % gently nudges notes over a fraction of a second; 50\u201370 % is firm but natural; "
                  "100 % snaps instantly for the hard-tuned effect."],
                 ["HUMANIZE", "0\u2013100 %", "Slows correction down on notes held longer than about 0.3 s, so the "
                  "natural rise and fall inside a long note survives while short notes are still caught quickly. "
                  "Long notes still end up in tune."],
                 ["VIBRATO", "0\u2013100 %", "Adds a steady 5.4 Hz vibrato to held notes. It starts about 0.2 s into "
                  "the note and fades in, the way trained singers do. 100 % is about \u00b138 cents. Use it with "
                  "CORRECTION above 50 % so the singer's own wobble is replaced rather than added to."],
                 ["TUNE ON", "on/off", "Switches pitch correction and vibrato in or out. Off still keeps the same "
                  "latency, so nothing moves in time."],
                 ["SMOOTH", "0\u2013100 %", "A gentle compressor that evens out the vocal level, with automatic make-up "
                  "gain. Higher settings lower the threshold (\u22128 to \u221230 dBFS) and raise the ratio (1.5:1 to 4:1)."],
                 ["WARMTH", "0\u2013100 %", "Up to +4 dB of body around 190 Hz, a small cut of the boxy 420 Hz area, and "
                  "soft saturation for a fuller, richer tone."],
                 ["PRESENCE", "0\u2013100 %", "Up to +6 dB around 3.2 kHz. Brings words forward and helps the vocal cut "
                  "through a mix."],
                 ["AIR", "0\u2013100 %", "Up to +7 dB high shelf from 11 kHz. Adds sheen and breathiness."],
                 ["VOICE ON", "on/off", "Switches SMOOTH, WARMTH, PRESENCE and AIR (and the 75 Hz low cut) in or out."],
                 ["DOUBLE", "0\u2013100 %", "Two copies 17 ms and 26 ms late, gently detuned by a few cents, placed left "
                  "and right. Makes one voice sound like a thicker, double-tracked part."],
                 ["SPACE", "0\u2013100 %", "A plate reverb with a 2 s decay and 22 ms pre-delay. Low end is kept out "
                  "of the reverb so it doesn't get muddy."],
                 ["STAGE ON", "on/off", "Switches DOUBLE and SPACE in or out."],
                 ["LEVEL", "\u221224 to +24 dB", "Output level."]],
                [1.2 * inch, 1.2 * inch, W - 2.4 * inch], compact=True),
          PageBreak()]

    # ---- 7 Finishes
    fw = (W - 10) / 2
    shots = [("silver.png", "Silver (default)"), ("gunmetal-blue.png", "Gunmetal Blue"),
             ("burnt-orange.png", "Burnt Orange"), ("vintage.png", "Vintage"),
             ("glacier-blue.png", "Glacier Blue"), ("pecan.png", "Pecan"),
             ("enamel-cream.png", "Polished Enamel Cream"), ("enamel-black.png", "Polished Enamel Black")]
    rows = []
    for i in range(0, 8, 2):
        rows.append([img(shots[i][0], fw), img(shots[i + 1][0], fw)])
        rows.append([p(shots[i][1], CAP), p(shots[i + 1][1], CAP)])
    grid = Table(rows, colWidths=[fw + 5, fw + 5])
    grid.setStyle(TableStyle([("LEFTPADDING", (0, 0), (-1, -1), 2), ("RIGHTPADDING", (0, 0), (-1, -1), 2),
                              ("TOPPADDING", (0, 0), (-1, -1), 1), ("BOTTOMPADDING", (0, 0), (-1, -1), 1)]))
    s += [p("7. Faceplate finishes", H1),
          p("Songbird comes in eight finishes. Choose one with the small round <b>FINISH</b> swatches at the bottom "
            "left of the faceplate. The selected swatch has an amber ring and its name is shown beside the swatches. "
            "Right-clicking the faceplate, or clicking the SONGBIRD logo, gives the same choices. "
            "\u201cHumble Bexar Audio\u201d is on every finish."),
          p("Six finishes are brushed metal. The two <b>Polished Enamel</b> finishes are smooth and glossy instead, "
            "with no brushing, like a hard-enamelled panel catching the studio light."),
          grid, Spacer(1, 8),
          table([["Finish", "Surface", "Lettering", "Knob caps"],
                 ["Silver (default)", "Brushed aluminium", "Black", "Aluminium"],
                 ["Gunmetal Blue", "Brushed dark blued steel", "White", "Blued steel"],
                 ["Burnt Orange", "Brushed burnt-orange metal", "White", "Bronze"],
                 ["Vintage", "Brushed champagne brass with darker worn edges and a light patina", "Dark brown", "Brass"],
                 ["Glacier Blue", "Brushed pale icy-blue metal", "Deep navy", "Frosted aluminium"],
                 ["Pecan", "Brushed warm brown metal", "Cream", "Copper"],
                 ["Polished Enamel Cream", "Glossy cream enamel (not brushed)", "Dark brown", "Chrome"],
                 ["Polished Enamel Black", "Glossy black enamel (not brushed)", "Cream", "Chrome"]],
                [1.6 * inch, 2.6 * inch, 1.05 * inch, W - 5.25 * inch]),
          Spacer(1, 6),
          p("The finish only changes the look. It's saved with your session, and the last finish you pick becomes the "
            "default for new instances (stored in <font face='Courier'>~/Library/Application Support/Humble Bexar "
            "Audio/Songbird.settings</font> on a Mac and <font face='Courier'>%APPDATA%\\Humble Bexar "
            "Audio\\Songbird.settings</font> on Windows).", SMALL),
          PageBreak()]

    # ---- 8 Starting settings
    s += [p("8. Starting settings", H1),
          table([["Goal", "Settings"],
                 ["Natural pop lead", "Key set or learned \u00b7 CORRECTION 55 \u00b7 HUMANIZE 45 \u00b7 VIBRATO 0\u201320 \u00b7 "
                                      "SMOOTH 40 \u00b7 WARMTH 30 \u00b7 PRESENCE 40 \u00b7 AIR 35 \u00b7 DOUBLE 0 \u00b7 SPACE 20"],
                 ["Unsure singer, needs lots of help", "Key set or learned \u00b7 CORRECTION 75 \u00b7 HUMANIZE 30 \u00b7 "
                                      "VIBRATO 40 \u00b7 SMOOTH 55 \u00b7 WARMTH 40 \u00b7 PRESENCE 35 \u00b7 AIR 30 \u00b7 DOUBLE 25 \u00b7 SPACE 30"],
                 ["Hard-tuned effect (hip-hop, pop)", "Exact key \u00b7 CORRECTION 100 \u00b7 HUMANIZE 0 \u00b7 VIBRATO 0 \u00b7 "
                                      "SMOOTH 50 \u00b7 PRESENCE 50 \u00b7 AIR 45 \u00b7 SPACE 15"],
                 ["Ballad", "CORRECTION 45 \u00b7 HUMANIZE 70 \u00b7 VIBRATO 35 \u00b7 SMOOTH 35 \u00b7 WARMTH 45 \u00b7 "
                            "PRESENCE 25 \u00b7 AIR 30 \u00b7 SPACE 40"],
                 ["Backing vocals", "CORRECTION 70 \u00b7 HUMANIZE 20 \u00b7 SMOOTH 60 \u00b7 WARMTH 20 \u00b7 PRESENCE 20 \u00b7 "
                                    "AIR 40 \u00b7 DOUBLE 60 \u00b7 SPACE 30"],
                 ["Rap / spoken word", "TUNE off (or CORRECTION 20, Chromatic) \u00b7 SMOOTH 60 \u00b7 WARMTH 35 \u00b7 "
                                       "PRESENCE 45 \u00b7 AIR 20 \u00b7 SPACE 10"],
                 ["Karaoke / live (standalone)", "CORRECTION 65 \u00b7 HUMANIZE 40 \u00b7 VIBRATO 25 \u00b7 SMOOTH 45 \u00b7 "
                                                  "DOUBLE 20 \u00b7 SPACE 35. Use headphones."]],
                [1.9 * inch, W - 1.9 * inch]),
          PageBreak()]

    # ---- 9 Best results
    s += [p("9. Getting the best results", H1),
          *bullets(["<b>Get the key right.</b> A wrong key pulls good notes to wrong ones. If something sounds worse "
                    "with Songbird on, try CHROMATIC: if that fixes it, the key or scale is wrong.",
                    "<b>One voice at a time.</b> Songbird follows one melody. Choirs, harmonies on one track, or a vocal "
                    "with loud spill from instruments confuse the pitch detector.",
                    "<b>Record dry.</b> Reverb or delay printed into the recording blurs the pitch. Use a dry take and add "
                    "SPACE afterwards.",
                    "<b>Leave headroom.</b> Aim for peaks around \u221210 to \u22126 dBFS going in.",
                    "<b>Use HUMANIZE before lowering CORRECTION.</b> If long notes sound stiff, raise HUMANIZE first; "
                    "this keeps the short notes tight.",
                    "<b>VIBRATO is for held notes.</b> It never shakes short notes, so you can set it and forget it.",
                    "<b>Compare fairly.</b> SMOOTH, WARMTH and the other tone controls change loudness. Match LEVEL before "
                    "deciding whether a change sounds better.",
                    "<b>Want to edit specific notes?</b> Songbird is automatic. For note-by-note editing, print the "
                    "vocal through Songbird and fix any stray note in your DAW's pitch editor."]),
          PageBreak()]

    # ---- 10 Troubleshooting
    s += [p("10. Troubleshooting", H1),
          table([["Problem", "What to try"],
                 ["Songbird doesn't appear in my DAW",
                  "Rescan plug-ins (Logic: Settings \u203a Plug-in Manager \u203a Reset &amp; Rescan Selection; Ableton: "
                  "Settings \u203a Plug-Ins \u203a Rescan; Reaper: F5 in the FX browser). On Windows, check it's 64-bit."
                  " Pro Tools needs AAX, which isn't included in 1.0."],
                 ["macOS blocks the installer", "Control-click it and choose Open, or allow it in System Settings \u203a "
                                                "Privacy &amp; Security \u203a Open Anyway."],
                 ["Notes jump to the wrong note", "The key or scale is wrong, or a pentatonic scale is too strict. Run "
                                                  "LEARN again on a longer section, or use CHROMATIC."],
                 ["It sounds robotic", "Lower CORRECTION and raise HUMANIZE. Turn VIBRATO down if the singer already has "
                                       "plenty of their own."],
                 ["Some notes aren't corrected", "Very quiet, breathy or growled notes may not be detected (the screen "
                                                 "shows no line there). Raise the input level, or use a cleaner take."],
                 ["Warbling or gargling sounds", "Usually other sounds in the track (spill, reverb, harmonies). Use a "
                                                 "dry, solo vocal and put Songbird first in the chain."],
                 ["The vocal is late while recording", "Songbird adds about 34 ms of delay. Bypass it while tracking, or "
                                                       "turn on your DAW's low-latency monitoring mode. Playback is "
                                                       "lined up automatically."],
                 ["LEARN says not enough singing", "Learn needs at least 3 s of clear, pitched singing. Play a longer "
                                                   "section with the vocal soloed."],
                 ["It's too loud / too quiet", "Use LEVEL. SMOOTH adds make-up gain, and WARMTH, PRESENCE and AIR add "
                                               "level too."],
                 ["DOUBLE and SPACE sound mono", "In Logic choose the Mono \u2192 Stereo version; in other DAWs put "
                                                 "Songbird on a stereo track or bus, or give the mono track stereo output."]],
                [1.8 * inch, W - 1.8 * inch]),
          PageBreak()]

    # ---- 11 Uninstall
    s += [p("11. Uninstalling", H1),
          p("macOS", H2),
          p("Delete these files (Finder \u203a Go \u203a Go to Folder):"),
          *bullets(["<font face='Courier'>/Library/Audio/Plug-Ins/Components/Songbird.component</font>",
                    "<font face='Courier'>/Library/Audio/Plug-Ins/VST3/Songbird.vst3</font>",
                    "<font face='Courier'>/Applications/Humble Bexar Audio/Songbird User Guide.pdf</font>",
                    "Optional: <font face='Courier'>~/Library/Application Support/Humble Bexar Audio/Songbird.settings</font>"]),
          p("Then rescan plug-ins in your DAW."),
          p("Windows", H2),
          p("Open <b>Settings \u203a Apps \u203a Installed apps</b>, find <b>Songbird</b> and choose <b>Uninstall</b>. "
            "Optionally delete <font face='Courier'>%APPDATA%\\Humble Bexar Audio\\Songbird.settings</font>."),
          p("iPhone and iPad", H2),
          p("Press and hold the Songbird app icon and choose <b>Remove App</b>. This also removes the AUv3."),
          Spacer(1, 10)]

    # ---- 12 Specs
    s += [KeepTogether([p("12. Specifications", H1),
          table([["Formats", "AU, VST3, standalone (macOS); VST3, standalone (Windows); AUv3, app (iOS / iPadOS)"],
                 ["Systems", "macOS 10.13 or later, universal (Apple Silicon and Intel); Windows 10/11 64-bit; iOS / iPadOS 12 or later"],
                 ["Channels", "Mono in \u2192 stereo out, stereo in \u2192 stereo out, mono \u2192 mono"],
                 ["Sample rates", "22.05 kHz to 192 kHz"],
                 ["Latency", "About 34 ms (reported to the host)"],
                 ["Pitch range", "75 Hz to 1050 Hz (low bass to high soprano)"],
                 ["Pitch accuracy", "Within 2 cents of the target on held notes in testing (Correction 100 %)"],
                 ["Pitch shifting", "Pitch-synchronous overlap-add (keeps formants), up to \u00b12 semitones"],
                 ["Manufacturer / plug-in codes", "Hmbx / Sgbd"]], [1.9 * inch, W - 1.9 * inch], header=False),
          Spacer(1, 10),
          p("Auto-Tune is a trademark of Antares Audio Technologies; Melodyne is a trademark of Celemony. Songbird is "
            "an independent design and isn't affiliated with either.", SMALL),
          p("\u00a9 Humble Bexar Audio.", SMALL)])]

    doc = SimpleDocTemplate(OUT, pagesize=letter, leftMargin=0.8 * inch, rightMargin=0.8 * inch,
                            topMargin=0.8 * inch, bottomMargin=0.8 * inch, title="Songbird User Guide",
                            author="Humble Bexar Audio")
    doc.build(s, onFirstPage=on_page, onLaterPages=on_page)
    print("wrote", OUT)


if __name__ == "__main__":
    build()
