from pathlib import Path
import os
import json
from PIL import Image,ImageDraw,ImageFont
from reportlab.pdfgen import canvas
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import ImageReader
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import Paragraph
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from xml.sax.saxutils import escape

base=Path(__file__).resolve().parents[2]
out=Path(os.environ.get('CFSYNTHEX_MANUAL_OUT', str(base / 'dist'))).resolve()
out.mkdir(parents=True, exist_ok=True)
figures=Path(__file__).resolve().parent / 'images'
skin=base/'plugins/CFSynthex/skins'
data=json.loads((skin/'TUI.json').read_text())['pageData']
tabs={x['tabName']:x['componentDefinition']['componentsData'] for x in data['tabs']}
defs={x['key']:x['value'] for x in data['componentDefinitions']['localComponentDefinitions']}
fonts=Path(os.environ.get('CFSYNTHEX_DEJAVU_FONT_DIR', '/usr/share/fonts/truetype/dejavu'))
for tag, fn in [('Body','DejaVuSans.ttf'),('Bold','DejaVuSans-Bold.ttf'),('Display','DejaVuSerif.ttf'),('Mono','DejaVuSansMono.ttf')]:
 pdfmetrics.registerFont(TTFont(tag,str(fonts/fn)))
pdfmetrics.registerFontFamily('Body',normal='Body',bold='Bold',italic='Body',boldItalic='Bold')
names=next(x['value'] for x in data['replacementStrings'] if x['key']=='Parameter 1')
def pid(h): return int(h.split()[-1]) if isinstance(h,str) and h.startswith('Parameter ') else -1
def render(tab, view=0):
 if tab=='HOME':return Image.open(figures/'home.png')
 if tab=='SEQ' and view==0:return Image.open(figures/'sequencer.png')
 image=Image.new('RGBA',(1280,628),'#222121')
 state={424:0,425:0,426:0,427:view if tab=='FX' else 0,428:view if tab=='SEQ' else 0,156:0,137:1}
 for w in tabs[tab]:
  b=w['bounds']; c=w['componentData']; d=c['data']
  visible=True
  for condition in b.get('additionalInvalidatingHandles',[]):
   parts=condition.split('/',3)
   if parts[0]=='IndexedEnabling' and len(parts)==4 and int(parts[1])!=state.get(pid(parts[3]),0):visible=False;break
  if not visible:continue
  x,y,wd,ht=map(int,b['bounds'].split())
  h=pid(d.get('handleName'))
  if c['type']=='Image':
   im=Image.open(skin/d['image']).convert('RGBA')
   if d.get('numFrames',1)>1:
    size=im.height//d['numFrames']; ix=min(d['numFrames']-1,state.get(h,0))
    im=im.crop((0,ix*size,im.width,(ix+1)*size))
  elif c['type']=='Button':
   im=Image.open(skin/d['onImage' if state.get(h,0)==d['buttonId'] else 'offImage']).convert('RGBA')
  elif c['type'] in defs:
   k=next((v['componentData']['data'] for v in defs[c['type']]['componentsData'] if v['componentData']['type']=='Knob'),None)
   if not k: continue
   im=Image.open(skin/k['filmStrip']).convert('RGBA')
   size=im.height//k['numFrames']; ix=k['numFrames']//2
   im=im.crop((0,ix*size,im.width,(ix+1)*size))
  elif c['type']=='Label':
   # The render intentionally leaves live numeric text to the actual host.
   vals={1:names[0],155:'Follow Upper',406:'1',447:'001',452:'Posição vazia'}
   if h in vals:
    ImageDraw.Draw(image).text((x+wd//2,y+ht//2),vals[h],font=ImageFont.truetype(str(fonts/'DejaVuSans.ttf'),min(ht-1,21)),fill='#ece1c5',anchor='mm')
   continue
  else:continue
  image.alpha_composite(im.resize((wd,ht),Image.Resampling.LANCZOS),(x,y))
 return image.convert('RGB')

W,H=595.3,841.9
cream='#f5efe3'; ink='#24211d'; muted='#5f5443'; brass='#a46a37'; line='#d3bfa1'; bg='#221e1b'
pdf=canvas.Canvas(str(out/'CFSynthex-Manual-EN.pdf'),pagesize=(W,H))
pdf.setTitle('CFSynthex 1.1.4 | User Manual');pdf.setAuthor('Synth Patch Vault')
num=0
def style(size=10, color=ink, font='Body', leading=None):
 return ParagraphStyle('p',fontName=font,fontSize=size,textColor=HexColor(color),leading=leading or size*1.39,spaceAfter=0)
def text(html,x,y,width=W-88,size=10,color=ink,font='Body',leading=None):
 q=Paragraph(html,style(size,color,font,leading));_,height=q.wrap(width,H);q.drawOn(pdf,x,y-height)
 return y-height
def rect(x,y,w,h,fill):
 pdf.setFillColor(HexColor(fill));pdf.rect(x,y,w,h,stroke=0,fill=1)
def page(title,group,subtitle=''):
 global num
 num+=1
 pdf.bookmarkPage(f"pagina-{num}")
 pdf.addOutlineEntry(title,f"pagina-{num}")
 rect(0,0,W,H,cream);rect(0,H-9,W,9,brass)
 text('CFSYNTHEX  /  USER MANUAL',44,803,450,9,muted,'Bold')
 text(group.upper(),44,771,500,10,brass,'Bold')
 y=text(escape(title),44,748,510,35,ink,'Display')-8
 if subtitle:y=text(subtitle,45,y,505,11,muted)-12
 pdf.setStrokeColor(HexColor(line));pdf.line(44,48,W-44,48)
 text('SYNTH PATCH VAULT  •  1.1.4',44,39,350,8,muted,'Bold')
 pdf.setFillColor(HexColor(muted));pdf.setFont('Mono',9);pdf.drawRightString(W-44,31,f'{num:02}')
 return y
def image(im,y,caption='',points=()):
 im=ImageReader(im)
 w=507;h=w*628/1280
 pdf.drawImage(im,44,y-h,w,h)
 for number,px,py in points:
  xx=44+w*px/1280; yy=y-h*py/628
  pdf.setStrokeColor(HexColor('#fbdeb1'));pdf.setLineWidth(1.4)
  pdf.setFillColor(HexColor('#9e492f'));pdf.circle(xx,yy,9,fill=1,stroke=1)
  pdf.setFont('Bold',9);pdf.setFillColor(HexColor('#ffffff'));pdf.drawCentredString(xx,yy-3,str(number))
 return text(caption,44,y-h-7,507,8,muted)-17 if caption else y-h-17
def rows(y,content):
 for name,desc in content:
  a=text(escape(name),45,y,134,9,brass,'Bold')
  b=text(desc,188,y,360,9.3)
  y=min(a,b)-10
 if y<55: raise RuntimeError(f'Página {num} excede a área vertical: {y:.0f}')
 return y
def prose(y,*paras):
 for p in paras:y=text(p,44,y,507,10.2)-13
 return y
def note(y,body):
 h=44 if len(body)<125 else 61
 rect(44,y-h,507,h,'#eee1cd')
 text(body,55,y-9,484,9.1,muted)
 return y-h-14
def end():pdf.showPage()
def section(title, subtitle, rows_data, tab=None, view=0, pts=()):
 y=page(title,'Panel reference',subtitle)
 if tab:y=image(render(tab,view),y,'MPC screen • rendered from the plug-in interface assets.',pts)
 rows(y,rows_data);end()
num+=1;rect(0,0,W,H,bg);rect(0,H-9,W,9,brass)
text('SYNTH PATCH VAULT',45,782,500,12,'#dbb08a','Bold')
logo=Image.open(skin/'panel.png').convert('RGB').crop((29,6,495,72))
pdf.drawImage(ImageReader(logo),44,686,505,71)
text('User Manual',45,651,505,34,'#f5ead8','Display')
text('Sound programming and the four-track sequencer',46,590,502,12,'#dcc7a9')
pdf.drawImage(ImageReader(render('HOME')),44,277,507,248)
text('CFSYNTHEX 1.1.4  /  MPC  /  ENGLISH',46,249,505,11,'#dbb08a','Bold')
text('An open-source instrument inspired by Mario Maggi’s Elka Synthex. The engine is based on Scintilla for the FM-1 by Joakim Eriksson and contributors.',46,216,490,12,'#e8d7be')
text('CONTROL REFERENCE AND HANDS-ON EXERCISES',46,76,500,9,'#dbb08a','Bold')
end()

y=page('Contents','Navigation','Look up individual controls in the panel reference, then try the four-track sequencer exercise.')
rows(y,[('03','Installation and first sound'),('04','Home, banks and programs'),('05','Patches, Upper and Lower, User bank'),('06–07','Tuning, Vintage and oscillators'),('08–09','Glide, noise and the multimode filter'),('10','Filter and amplifier envelopes'),('11–12','LFOs, chorus and volume'),('13–15','Effects and programming a sound'),('16–17','Sequencer transport, setup and voice routing'),('18–19','Four-track step sequence and real-time recording'),('20','Troubleshooting, credits and references'),('21–22','Visual panel reference'),('23','Desktop VST3 and MIDI Learn')])
end()

y=page('Installation','Getting started','CFSynthex runs as an external VST2 instrument on MPC. The package includes 32-bit and 64-bit ARM builds.')
y=rows(y,[('01  Extract','Unzip the package. Keep the entire <b>Synth Patch Vault - VST - CFSynthex</b> folder together.'),('02  Copy','Copy it to <b>VST2 Plugins</b> at the root of the MPC drive. If you already saved sounds, preserve the <b>CFSynthex User</b> folder.'),('03  Enable','In MPC OS 3.10.1, go to <b>Preferences → Enhancements (Beta)</b>. Enable <b>Enhancements</b> and <b>External Plugin Support</b>.'),('04  Load','Create an instrument track and select <b>CFSynthex</b> from the external plug-ins. Use a 44.1 kHz project as described in the package instructions.'),('05  Play','On HOME, pick a bank and press a PROGRAM button. The selected name appears in the upper-right box.'),('06  Set levels','Use <b>Master</b> on the CHORUS page. For two-layer sounds, adjust <b>Layer Balance</b>.')])
note(y,'<b>User bank.</b> This edition writes .cfpatch files. Keep your 1.1.3 .cfs files. The current build does not import them.');end()

section('HOME','Load a sound from the panel or tap the preset name to open the browser.',[
 ('1  Preset name','Shows the active Upper program and updates when you load a sound. Tap to open the browser.'),('2  BANK','Selects the group of sounds assigned to the PROGRAM buttons below the instrument image.'),('3  PROGRAM','Loads one sound from the selected bank. Its button LED marks the active program.'),('Preset browser','Select a bank and preset row. Press <b>Apply</b> (Aplicar) to load or <b>Back</b> (Voltar) to close the list.')],'HOME',pts=((1,922,37),(2,98,545),(3,501,545)))

section('PATCHES','Choose the two layer sounds and save programs into 128 User slots.',[
 ('Upper / Lower','Select a sound for each layer. <b>Follow Upper</b> lets Lower follow the Upper program.'),('User Destination','Choose slot 001–128. The readout shows its saved name or indicates an empty slot.'),('Store User','Saves the current sound. If the slot is occupied, confirm or cancel the overwrite.'),('Recall a saved sound','Find the slot in the User banks. The plug-in reloads saved sounds from disk when reopened.'),('Layer editing','Select <b>UPPER</b> or <b>LOWER</b> on the synthesis pages before making adjustments.')],'PATCHES')

section('Tuning and Vintage','Set the pitch and choose how the layers respond across the keyboard.',[
 ('Master / Fine Tune','Master Tune transposes in semitones. Fine Tune adjusts pitch in cents.'),('Osc 2 Tune / Sync','Tune offsets oscillator 2. Sync resets its phase from oscillator 1. Sweep Tune with Sync on to hear the harmonic change.'),('Vintage / Age','Vintage enables component variation. Age runs from 0 to 50 years in five-year steps. Compare a held chord at 0, 25 and 50.'),('Single / Split / Double','Single plays one layer. Split assigns separate keyboard zones. Double plays both layers. Split Note sets the zone boundary.'),('Key Assign / Voices','Poly plays multiple notes, Mono plays one, and Unison stacks voices. Voices limits polyphony. Unison Spread detunes stacked voices.')],'TUNING')

section('OSC 1 and OSC 2','Each oscillator has waveform, register, pulse width and level controls.',[
 ('Waveform','TRI is smooth, SAW has more high harmonics, and SQR and PUL have a hollow edge. X-PWM uses the other oscillator to modulate pulse width.'),('Octave','Chooses the register. 16′ sounds below 8′ and 4′ sounds above it. Mix registers for more weight or brightness.'),('Pulse Width / Level','Pulse Width changes the pulse duty cycle. Level controls how much of the oscillator enters the layer mixer.'),('Cross 2→1 / Cross 1→2','Adjusts how strongly one oscillator modulates the other’s pulse width. Raise the amount while holding a note.'),('Ring / Sync','Ring adds sum and difference tones for metallic sounds. Sync locks phase resets and can produce sharper harmonic sweeps.')],'OSC 1')

section('Glide and Noise','Connect pitches with glide or add texture with the noise generator.',[
 ('Glide Mode','Off disables pitch movement. Glide offsets the note onset and returns to pitch. Portamento slides from the previous note to the next.'),('Glide Time / Amount','Controls how long the movement lasts and how far it travels.'),('OSC 1 / OSC 2','Selects which oscillators respond. Their individual Amt and Time controls set the offset and return speed.'),('Noise Level','On NOISE, controls the noise in the mixer. A small amount adds breath. More noise works well for percussion and sound effects.'),('White / Pink','White noise sounds brighter. Pink noise puts relatively more energy in the lows and sounds softer.')],'GLIDE')

section('Multimode Filter','Shape brightness, resonance and response to key position and velocity.',[
 ('Mode','LP 24 and LP 12 cut highs at different slopes. BP 12 and BP 6 pass a band of frequencies. HP 12 cuts lows.'),('Frequency / Res','Frequency moves the cutoff. Res emphasizes frequencies around it. Sweep the cutoff at low resonance first, then raise Res to compare.'),('Key Track','Makes cutoff follow the notes you play. With low tracking, high notes may sound relatively darker.'),('Env Amount / Env > Cutoff','Sets the direction, depth and contribution of the filter envelope to cutoff modulation.'),('Vel > Cutoff / Vel > Amp','Makes key velocity affect brightness or volume. Alternate soft and hard keystrokes to hear the response.')],'FILTER')
section('ADSR Envelopes','FILTER ENV shapes brightness. AMP ENV shapes volume.',[
 ('Attack','Time from note-on to the envelope peak. Short times act immediately. Longer times produce a gradual entrance.'),('Decay','Time from the attack peak to the sustain level. A short decay helps separate plucked notes.'),('Sustain','Level while the key is held. It sets the remaining filter modulation in FILTER ENV and the held volume in AMP ENV.'),('Release','Time for the envelope to fall after note-off. Use a short release for dry notes and a longer release for a tail.'),('Retrigger / Release Enable','Retrigger restarts the envelope when the voice mode permits. Release Enable determines whether the programmed release is used where the control is available.')],'FILTER ENV')

section('LFO 1 and LFO 2','The low-frequency oscillators can move pitch, brightness, level and pulse width.',[
 ('Wave / Sync','TRI is smooth, SQR alternates two levels, ramps sweep one way and S and H or Random adds stepped variation. Sync resets phase according to voice behavior.'),('Rate / Delay','Rate sets speed. Delay postpones modulation after note-on, useful for vibrato that enters after the attack.'),('Depth A / Depth B','Adjust the amounts for the two modulation groups. Start low for subtle motion.'),('Osc 1/2, PW 1/2','Routes the LFO to pitch or pulse width. Similar pitch amounts on both oscillators give more uniform vibrato.'),('Cutoff / Amp / Stick','Cutoff creates wah-like motion, and Amp creates tremolo. LFO 2 also offers Stick X/Y routing to pitch, filter and the LFOs.')],'LFO 1')

section('Chorus, Envelope and Volume','Set the native chorus and balance the output.',[
 ('Chorus I / II / III','Select one of three modes. Choose a layer and compare the modes using the same chord.'),('Auto / Off / On','Auto follows the preset. Off disables the effect. On forces it on.'),('Rate / Depth / Mix','Rate is the modulation speed, Depth is the sweep amount and Mix blends the processed sound. Try a low Mix for subtle stereo width.'),('Hold / Env > Osc 2','Hold sustains notes according to the current mode. Env > Osc 2 routes envelope movement to oscillator 2 pitch.'),('Layer Balance / Master','Balance sets the relative output of Upper and Lower. Master adjusts the overall output.')],'CHORUS')

section('FX and Routing','Select On/Off for each effect and press SET to edit. Press ← FX to return.',[
 ('Scintilla Reverb','Mode selects Plate, Room, Hall or Galactic. Size adjusts the space, Damp softens the high end of the tail and Mix sets the blend.'),('TapeDelay2','Time sets echo spacing, Feedback sets repeats, Tone changes brightness, Resonance emphasizes coloration and Flutter introduces tape-like pitch movement. Mix sets the wet amount.'),('BBD Delay','Time, Feedback and Tone set echo spacing, repeats and filtering. Mix sets the wet level. Lower Tone for darker echoes.'),('Greyhole','Time and Size set the scale, Damp darkens the tail, Diffusion spreads the reflections and Feedback sustains them. Mix blends the result.')],'FX')

section('Modulation Effects','Try a short phrase and a sustained chord. Use moderate Mix to compare wet and dry signals.',[
 ('Flanger','Rate controls sweep speed, Depth its range and Feedback the metallic edge. Phase selects normal or inverted polarity. Mix blends the effect.'),('ChowPhaser','Rate and Depth move the phase notches. Feedback makes them more pronounced and Stages sets their number. Mix sets the blend.'),('Diffuse Echo','Time and Feedback control echo spacing and repeats. Spread broadens the stereo image. Mix sets the processed level.'),('Space Mod','Mode selects Comb, Chorus, Vibrato or Double. Rate, Depth and Feedback shape the modulation. Mix sets its contribution.'),('Q-Links','SET opens the loaded effect values. In Screen Mode, use the available Q-Link groups to adjust those controls.')],'FX',7)

y=page('Program Your First Sound','Sound design exercise','Build a dark pluck with a defined attack and a little movement.')
y=rows(y,[('01  Pick a starting sound','Load <b>Chunky Synth</b> from HOME and select Upper for editing.'),('02  Set the mixer','Use SAW in OSC 1 and PUL in OSC 2. Set OSC 1 slightly louder. Adjust OSC 2 Pulse Width to taste.'),('03  Set the filter','Choose LP 24. Lower Frequency until the sound darkens, then add a little Res and a positive Env Amount.'),('04  Shape the attack','In FILTER ENV, set short Attack and Decay with low Sustain. In AMP ENV, use short Attack, moderate Sustain and brief Release.'),('05  Add movement','Select TRI in LFO 1 and route a little to PW 2. Raise Delay to make the movement enter after the attack.'),('06  Finish and save','Try Chorus I with low Mix. Set Master, choose an empty User Destination and press Store User. Reload the slot to confirm it saved.')])
note(y,'<b>Listening check.</b> Play a short note and then hold a chord. Compare attack, brightness, movement and tail.');end()

y=page('Sequencer','Sequencer reference','Four monophonic tracks can play together. Each stores its own pattern and can be assigned to a layer in Split mode.')
y=image(render('SEQ'),y,'① Pulse settings  •  ② Transport  •  ③ Track selection  •  ④ Events and pages.',((1,86,190),(2,654,312),(3,1204,131),(4,345,550)))
rows(y,[('Frequency / Gate','Frequency sets the pulse rate. Gate sets how long the note stays open during a pulse.'),('Sequence 1–4','Selects the track shown in the grid and targeted by Record, Delete and Clear Track. Play Lines independently controls which tracks play.'),('Record / Beats / Rests','Record arms or ends writing. In Step, Beats/Rests inserts a rest or extends a held note. In Real Time, it can start capture with silence.'),('Delete / Clear Track','Delete removes the last event during step recording. Clear Track erases the selected track. The grid updates during edits.'),('Play / Stop / Reset','Play starts from the beginning. Stop/Ready stops playback or arms keyboard start while stopped. Reset stops and returns to the beginning.'),('Loop / Follow Keys','Loop repeats the pattern. Follow Keys transposes it from notes inside the trigger range. Turn it off to play at the recorded pitches.'),('Event Page / Setup','The arrows navigate eight pages of 16 events per track. Setup opens recording mode, play lines, voice assignment and keyboard range.')]);end()

section('Sequencer Setup','Open SETUP below the grid. These options leave your recorded notes intact.',[
 ('Rec Mode','Step stores notes and rests as individual actions. Real Time quantizes your performance to the sequencer’s Frequency.'),('Play Lines 1–4','Enables or mutes each track in playback. Use it to audition the bass alone or combine the four tracks.'),('Voice Assignment','In Split, assign a track to Upper, Lower or Both. In Single, playback uses Upper. In Double, it uses both layers.'),('Key Set','Arms selection of the reference note. Press the key that should play the sequence at its recorded pitch.'),('Seq Split','Arms selection of the highest trigger key. Notes above that boundary remain available for playing the instrument.'),('Follow Keys','When on, a key in the trigger range shifts the pattern relative to Key Set. When off, the pattern stays at its recorded pitch.')],'SEQ',1)
y=page('Four Tracks in Step Mode','Sequencer exercise','Build an eight-pulse pattern. Start with Frequency around 8 Hz, Gate at 65% and LOOP on.')
y=prose(y,'<b>Set up.</b> In SETUP, select Step and enable all four Play Lines. For separate voices, use Split and assign track 1 to Lower and tracks 2–4 to Upper. Turn Follow Keys off while entering the pattern.')
grid=[['TRACK','1','2','3','4','5','6','7','8'],['1 · Bass','C2','—','C2','—','G2','—','G2','—'],['2 · Motif','C4','E♭4','G4','—','C4','E♭4','G4','—'],['3 · Pulse','C5','—','C5','—','C5','—','C5','—'],['4 · Answer','—','G3','—','B♭3','—','G3','—','C4']]
for ir,row in enumerate(grid):
 rect(44,y-27,507,26,'#ded0b9' if not ir else '#eee3d1' if ir%2 else '#f8f2e6')
 for k,v in enumerate(row):
  text(v,53 if not k else 170+(k-1)*47,y-6,110 if not k else 43,8.8,ink,'Bold' if not ir or not k else 'Body')
 y-=27
y-=15
y=rows(y,[('01  Record track 1','Select 1, press RECORD and enter C2. Release the key and press BEATS / RESTS to add a rest. Follow the table and press RECORD again to finish.'),('02  Record tracks 2–4','Select each track before pressing RECORD. To start track 4 with silence, press BEATS / RESTS before the first note.'),('03  Correct and play','Use DELETE to remove the last event while recording. To start the entire track again, select it and press CLEAR TRACK. Press PLAY to hear the four tracks together.'),('04  Extend a note','As a variation, hold C2 while pressing BEATS / RESTS. This adds a pulse to the note. Count that pulse toward the eight-pulse total.')])
note(y,'<b>Key.</b> — is one pulse of silence. The grid shows events. An extended note or rest can take up more than one pulse.');end()

y=page('Record in Real Time','Sequencer exercise','Use the existing parts as a backing while you record a new answer on track 4.')
y=rows(y,[('01  Configure','In SETUP choose Real Time. Leave tracks 1–3 enabled and select track 4 for recording. Listen to the pulse set by Frequency.'),('02  Arm','Press RECORD and then STOP / READY. Play a first note to begin capture. To start with silence, press BEATS / RESTS before playing.'),('03  Perform','Play one note at a time on track 4. The other enabled tracks play as you record. Durations are measured in pulses and the grid updates while you play.'),('04  End capture','Press RECORD or STOP / READY to finish. To re-record track 4, select it and press CLEAR TRACK.'),('05  Play the result','Enable track 4 in Play Lines if muted. Press PLAY and compare playback with LOOP on and off.'),('06  Transpose','Use KEY SET to choose C3, then set SEQ SPLIT to include D3. While the pattern plays with FOLLOW KEYS on, press D3 to move the pattern up two semitones. Switch FOLLOW KEYS off to return to the recorded pitch.')])
note(y,'<b>Transport check.</b> With LOOP off, the PLAY LED should turn off at the end. With LOOP on, press PLAY again or press STOP / READY to stop.');end()

y=page('Notes and Credits','Reference','CFSynthex is an independent open-source project.')
y=prose(y,'<b>The interface is missing.</b> Check external plug-in support and make sure you copied the complete MPC installation folder. The assets, instrument photo and icon come in that folder.',
 '<b>The sequence is silent.</b> Check for events in the grid, enable the track in Play Lines and verify the voice assignment and layer mode. Use PLAY to start directly.',
 '<b>A saved sound is missing.</b> Confirm the destination and whether saving completed. If the slot already contained a sound, confirm the overwrite. The install drive must be writable.',
 '<b>Project and engine.</b> CFSynthex by chlfeijao / Synth Patch Vault. Original instrument by Mario Maggi and Elka. The engine and sound bank build on <b>Scintilla for FM-1</b> by Joakim Eriksson and contributors. The <b>Elka_Synthex_Emulator</b> ROM by pecostm32 was used to check factory presets.',
 '<b>Effects, artwork and SDK.</b> Chris Johnson / Airwindows (TapeDelay2), Jatin Chowdhury / ChowDSP (BBD and Phaser), Julian Parker and Till Bovermann (Greyhole), GRAME and Faust library contributors, Matt Friedman (reference photography) and inMusic (MPC SDK). See CREDITOS.md and the accompanying license notices.')
rows(y,[('Project','<link href="https://github.com/chlfeijao/CFSynthex" color="#9b582f">github.com/chlfeijao/CFSynthex</link>'),('Sound engine','<link href="https://github.com/joakimeriksson/scintilla-fm1" color="#9b582f">github.com/joakimeriksson/scintilla-fm1</link>'),('License','The port is GPL-3.0-only. Third-party components retain their own licenses and notices.')]);end()

y=page('Oscillator and Noise','Visual reference','OSC 2 controls the second oscillator. NOISE provides its own mixer level and noise color.')
y=image(render('OSC 2'),y,'OSC 2 • Select a layer before editing the waveform.')
image(render('NOISE'),y,'NOISE • Compare White and Pink at the same level.');end()

y=page('Amplifier and LFO 2','Visual reference','AMP ENV shapes amplitude. LFO 2 adds a second modulation source and the performance stick routes.')
y=image(render('AMP ENV'),y,'AMP ENV • Attack, Decay, Sustain and Release.')
image(render('LFO 2'),y,'LFO 2 • Choose a waveform, then adjust how much it affects each destination.');end()

y=page('Desktop VST3','Test build','The Windows and macOS plug-ins share the same sound engine and use the DAW’s native parameter editor.')
y=rows(y,[('Windows x64',r'Extract the ZIP. Copy the whole <b>CFSynthex.vst3</b> folder to the VST3 location in your DAW. The usual default is <b>C:\Program Files\Common Files\VST3</b>.'),('macOS Intel and Apple Silicon','Copy <b>CFSynthex.vst3</b> to <b>~/Library/Audio/Plug-Ins/VST3</b>. The Universal test build requires macOS 13 or later and is not Apple-notarized.'),('First sound','Rescan plug-ins, load CFSynthex on an instrument track and route MIDI to it. Use the DAW’s program selector and parameter editor.'),('MIDI Learn','Adjust the target parameter, activate MIDI Learn and move your MIDI CC controller. The DAW must route CC messages to the instrument. MIDI Clear removes assignments.'),('Framework','The desktop edition uses the DISTRHO Plugin Framework by Filipe Coelho and contributors. See the package credits and license.')])
note(y,'<b>Platform notes.</b> The 15 illustrated screens are from the MPC edition. The desktop builds were compiled on Linux and require testing in a Windows or macOS DAW.')
end()
pdf.save()
print(num,'pages')
