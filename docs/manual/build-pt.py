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
pdf=canvas.Canvas(str(out/'CFSynthex-Manual-PT.pdf'),pagesize=(W,H))
pdf.setTitle('CFSynthex 1.1.4 | Manual do usuário');pdf.setAuthor('Synth Patch Vault')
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
 text('CFSYNTHEX  /  MANUAL DO USUÁRIO',44,803,450,9,muted,'Bold')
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
 y=page(title,'Painel',subtitle)
 if tab:y=image(render(tab,view),y,'Interface MPC • representação a partir dos recursos do plugin.',pts)
 rows(y,rows_data);end()
# Capa
num+=1;rect(0,0,W,H,bg);rect(0,H-9,W,9,brass)
text('SYNTH PATCH VAULT',45,782,500,12,'#dbb08a','Bold')
logo=Image.open(skin/'panel.png').convert('RGB').crop((29,6,495,72))
pdf.drawImage(ImageReader(logo),44,686,505,71)
text('Manual do usuário',45,651,505,34,'#f5ead8','Display')
text('Síntese, programação e sequenciador de quatro pistas',46,590,502,12,'#dcc7a9')
pdf.drawImage(ImageReader(render('HOME')),44,277,507,248)
text('CFSYNTHEX 1.1.4  /  MPC  /  PORTUGUÊS',46,249,505,11,'#dbb08a','Bold')
text('Instrumento de código aberto inspirado no Elka Synthex de Mario Maggi. Motor baseado no Scintilla para FM-1, de Joakim Eriksson e contribuidores.',46,216,490,12,'#e8d7be')
text('GUIA DE REFERÊNCIA E EXERCÍCIOS',46,76,500,9,'#dbb08a','Bold')
end()
y=page('Índice','Navegação','Use as seções do painel como referência e siga o exercício de quatro pistas para conhecer o fluxo completo.')
rows(y,[('03','Instalação e primeiro som'),('04','HOME e seleção de banco'),('05','PATCHES, Upper e Lower, banco User'),('06–07','TUNING, Vintage e osciladores'),('08–09','Glide, ruído e filtro'),('10','Envelopes de filtro e amplificador'),('11–12','LFO 1 e LFO 2, chorus e volume'),('13–15','FX, parâmetros e programação de um som'),('16–17','SEQ e SETUP, transporte e roteamento'),('18–19','Exercício de quatro pistas e gravação em tempo real'),('20','Solução de problemas, créditos e referências'),('21–22','Atlas visual das seções'),('23','VST3 de desktop e MIDI Learn')])
end()
y=page('Instalação','Comece aqui','No MPC, o CFSynthex roda como instrumento VST2 externo. O pacote inclui binários ARM de 32 e 64 bits.')
y=rows(y,[('01  Extraia','Descompacte o arquivo para MPC. Separe a pasta <b>Synth Patch Vault - VST - CFSynthex</b>, com todos os arquivos dentro.'),('02  Copie','Copie a pasta inteira para <b>VST2 Plugins</b> na raiz do SSD ou da mídia de teste do MPC. Preserve a pasta <b>CFSynthex User</b> se já houver sons gravados nela.'),('03  Ative','No MPC OS 3.10.1, abra <b>Preferences → Enhancements (Beta)</b> e habilite <b>Enable Enhancements</b> e <b>External Plugin Support</b>.'),('04  Abra','Crie uma faixa de instrumento e escolha <b>CFSynthex</b> na lista de plugins externos. Use 44,1 kHz conforme as instruções do pacote.'),('05  Toque','Abra HOME, selecione um banco e toque um botão PROGRAM. Confira o nome no canto superior direito e toque algumas notas.'),('06  Ajuste','Gire <b>Master</b> na página CHORUS até atingir o nível desejado. Se estiver usando dois timbres, ajuste <b>Layer Balance</b>.')])
note(y,'<b>Banco de usuário.</b> Esta edição grava arquivos .cfpatch. Guarde os .cfs da edição 1.1.3 para recuperação futura.');end()
section('HOME','Escolha o programa pelo painel ou abra o navegador pela caixa de timbre.',[
 ('1  Nome do timbre','Mostra o programa Upper ativo. Toque na caixa para abrir a lista. O nome muda ao selecionar um novo programa.'),('2  BANK','Escolhe o grupo de programas disponíveis nos botões inferiores.'),('3  PROGRAM','Carrega o programa correspondente ao banco selecionado. O LED identifica a posição ativa.'),('Navegador','Selecione o banco e a linha de timbre, confirme em <b>Aplicar</b> ou feche com <b>Voltar</b>.')],'HOME',pts=((1,922,37),(2,98,545),(3,501,545)))
section('PATCHES','Escolha as duas camadas e grave seus próprios sons em um dos 128 slots User.',[
 ('Upper / Lower','Selecione o timbre de cada camada pelo navegador. <b>Follow Upper</b> permite ao Lower seguir o programa Upper.'),('User Destination','Escolha a posição 001–128. Confira o nome do som salvo ou a indicação de posição vazia.'),('Store User','Grava o som atual. Se o slot estiver ocupado, confirme ou cancele a substituição antes de prosseguir.'),('Reabrir','Feche e abra o plugin para recarregar o banco. Selecione o slot no grupo User do navegador.'),('Edição por camada','Em cada página de síntese, selecione <b>UPPER</b> ou <b>LOWER</b> antes de ajustar os controles.')],'PATCHES')
section('TUNING e Vintage','Afine o instrumento e escolha como o teclado distribui as camadas.',[
 ('Master / Fine Tune','Transpõe a afinação geral em semitons e faz a correção fina em cents. Use Master para intervalos e Fine Tune para pequenos ajustes.'),('Osc 2 Tune / Sync','Ajusta o intervalo do oscilador 2. Sync sincroniza sua fase ao oscilador 1. Experimente variar Tune com Sync ligado.'),('Vintage / Age','Ativa tolerâncias entre osciladores e filtros. Teste 0, 25 e 50 anos. A idade avança de cinco em cinco anos.'),('Single / Split / Double','Uma camada, teclado dividido em duas zonas ou as duas camadas sobrepostas. Split Note define o ponto de divisão.'),('Key Assign / Voices','Poly abre várias notas, Mono toca uma nota e Unison empilha vozes. Voices limita a polifonia e Unison Spread separa a afinação das vozes empilhadas.')],'TUNING')
section('OSC 1 e OSC 2','Cada oscilador oferece forma de onda, registro, largura de pulso e nível.',[
 ('Forma de onda','TRI é suave, SAW tem mais harmônicos, SQR e PUL soam ocos e cortantes. X-PWM usa o outro oscilador para modular a largura de pulso.'),('Octave','Escolhe o registro. 16 pés soa abaixo de 8 pés e 4 pés soa acima. Combine registros para engrossar o som.'),('Pulse Width / Level','Pulse Width altera a proporção do pulso. Level define a intensidade de cada oscilador no próprio timbre.'),('Cross 2→1 / Cross 1→2','Controla o quanto o outro oscilador modula o pulso. Aumente aos poucos para ouvir as mudanças de cor.'),('Ring / Sync','Quando disponíveis no painel, Ring acrescenta somas e diferenças de frequência e tende a produzir timbres metálicos. Sync está na afinação e reforça o corte de fase.')],'OSC 1')
section('Glide e Noise','Use portamento para ligar alturas e ruído para acrescentar textura.',[
 ('Glide Mode','Off desliga o movimento. Glide aplica um desvio que volta à nota. Portamento desliza da altura anterior à nova.'),('Glide Time / Amount','Regula a duração e a extensão do movimento. Use tempos curtos para pequenas entradas ou tempos maiores para transições claras.'),('OSC 1 / OSC 2','Escolha quais osciladores respondem ao glide. Seus ajustes Amt e Time controlam o desvio e a velocidade de retorno de cada um.'),('Noise Level','Na página <b>NOISE</b>, ajuste o nível de ruído no mixer. Em baixa quantidade, acrescenta ar. Em níveis altos, serve para percussão e efeitos.'),('White / Pink','Branco tem mais brilho. Rosa concentra mais energia relativa nas frequências baixas e tende a soar mais suave.')],'GLIDE')
section('Multimode Filter','O filtro controla brilho, ressonância e o quanto o timbre responde às notas e à mão.',[
 ('Modo','LP 24/12 corta agudos com inclinações diferentes. BP 12/6 preserva uma faixa. HP 12 corta graves. Compare modos mantendo Frequency estável.'),('Frequency / Res','Frequency move o corte. Res aumenta o destaque ao redor dele. Experimente Res baixa no início e suba aos poucos.'),('Key Track','Faz o corte acompanhar o registro. Com pouco tracking, os agudos podem soar progressivamente mais abafados.'),('Env Amount / Env > Cutoff','Controlam a direção, a intensidade e a contribuição do envelope de filtro para a frequência de corte.'),('Vel > Cutoff / Vel > Amp','Aumentam a resposta à velocidade MIDI no brilho e na amplitude. Toque fraco e forte para ajustar de ouvido.')],'FILTER')
section('Envelopes ADSR','O envelope do filtro molda o brilho. O envelope do amplificador molda o volume.',[
 ('Attack','Tempo de subida depois de tocar. Curto dá ataque imediato. Longo cria entrada gradual.'),('Decay','Tempo de queda após o pico de ataque. Em plucks, use Decay curto para separar as notas.'),('Sustain','Nível mantido enquanto a tecla está pressionada. Em Filter Env é o nível de modulação. Em Amp Env é a amplitude sustentada.'),('Release','Tempo de queda ao soltar. Use valores curtos para notas secas e valores maiores para caudas suaves.'),('Retrigger / Release Enable','Retrigger reinicia o envelope quando o modo de voz permite. Release Enable determina a ação do release quando o controle estiver disponível.')],'FILTER ENV')
section('LFO 1 e LFO 2','Osciladores lentos para movimento de altura, brilho, volume e pulso.',[
 ('Wave / Sync','Escolha a forma. TRI suaviza, SQR alterna dois níveis, rampas varrem em uma direção e S and H/Random variam por etapas. Sync reinicia a fase conforme a voz.'),('Rate / Delay','Rate é a velocidade do movimento. Delay adia sua entrada após a nota, ideal para vibrato que surge depois do ataque.'),('Depth A / Depth B','Ajustam a intensidade dos grupos de modulação. Use poucos pontos para vibrato ou aumente para movimento evidente.'),('Osc 1/2, PW 1/2','Destinos de afinação e largura de pulso. Para vibrato uniforme, use quantidades próximas nos dois osciladores.'),('Cutoff / Amp','Cutoff faz wah ou varredura. Amp cria trêmolo. Na LFO 2, os controles Stick X/Y e seus destinos definem o efeito do movimento da alavanca no pitch, filtro e LFOs.')],'LFO 1')
section('Chorus, Envelope e Volume','Ajuste o chorus nativo e o balanço do instrumento.',[
 ('Chorus I / II / III','Modos do Chorus Synthex. Escolha a camada e compare ouvindo o mesmo acorde.'),('Auto / Off / On','Em Auto, vale o estado do patch. Off desativa e On força o efeito ligado.'),('Rate / Depth / Mix','Velocidade da modulação, extensão da oscilação e proporção de sinal processado. Mix baixo dá largura discreta.'),('Hold / Env > Osc 2','Hold sustenta notas conforme o modo. Env > Osc 2 envia o envelope ao pitch do oscilador 2 para ataques com variação de afinação.'),('Layer Balance / Master','Balance distribui a contribuição das duas camadas. Master ajusta a saída geral para a faixa do MPC.')],'CHORUS')
section('FX e roteamento','Abra FX, selecione On/Off e entre com SET. Use ← FX para voltar à lista.',[
 ('Scintilla Reverb','Mode escolhe Plate, Room, Hall ou Galactic. Size amplia o espaço, Damp suaviza agudos na cauda e Mix controla a presença.'),('TapeDelay2','Time é o intervalo entre ecos. Feedback repete, Tone muda o brilho, Resonance enfatiza a cor e Flutter introduz oscilação de fita. Mix dosa a saída.'),('BBD Delay','Time, Feedback e Tone definem duração, repetição e corte das repetições. Mix dosa o efeito. Experimente Tone baixo para ecos escuros.'),('Greyhole','Time e Size definem escala. Damp escurece a cauda, Diffusion espalha os ecos, Feedback mantém as repetições e Mix ajusta a presença.')],'FX')
section('FX de modulação','Ajuste ouvindo uma frase curta e um acorde sustentado. Use Mix moderado para comparar com o som seco.',[
 ('Flanger','Rate é a velocidade do movimento, Depth é a excursão e Feedback aumenta o caráter metálico. Phase alterna fase normal/invertida. Mix dosa o efeito.'),('ChowPhaser','Rate e Depth movem os cancelamentos de fase. Feedback aumenta a ênfase. Stages define quantas seções são usadas. Mix mistura o resultado.'),('Diffuse Echo','Time e Feedback controlam os ecos. Spread abre o espaço estéreo. Mix regula a proporção processada.'),('Space Mod','Mode seleciona Comb, Chorus, Vibrato ou Double. Rate, Depth e Feedback mudam a modulação. Mix controla a contribuição.'),('Q-Links','Ao entrar em SET, confirme a posição inicial do patch. Em Screen Mode, os Q-Links controlam os knobs daquela página nos grupos disponíveis.')],'FX',7)
y=page('Programe seu primeiro som','Exercício','Crie um pluck escuro com ataque definido e um pouco de movimento.')
y=rows(y,[('01  Parta de um som','Na HOME, escolha <b>Chunky Synth</b>. Em PATCHES, selecione a camada Upper para edição.'),('02  Monte o mixer','Use SAW em OSC 1 e PUL em OSC 2. Comece com o nível de OSC 1 acima do de OSC 2. Ajuste PW em OSC 2 até encontrar a textura.'),('03  Use o filtro','Selecione LP 24. Baixe Frequency até o som ficar mais escuro, com um pouco de Res. Adicione Env Amount positivo.'),('04  Dê forma ao ataque','Em Filter Env, use Attack curto, Decay curto e Sustain baixo. Em Amp Env, use Attack curto, Sustain moderado e Release breve.'),('05  Acrescente movimento','Em LFO 1, use TRI e pouca quantidade em PW 2. Aumente Delay para o movimento entrar depois do ataque.'),('06  Finalize e salve','Use Chorus I com Mix leve. Regule Master, escolha um User Destination livre e pressione Store User. Recarregue o slot para conferir.')])
note(y,'<b>Escuta rápida.</b> Toque a mesma nota curta e depois sustente um acorde. Compare ataque, brilho, movimento e cauda antes de salvar.');end()
y=page('Sequencer','SEQuenciador','Quatro pistas monofônicas podem tocar juntas. Cada uma grava um padrão próprio e pode ser encaminhada a Upper, Lower ou Both.')
y=image(render('SEQ'),y,'① frequência e gate  •  ② transporte  •  ③ pista de edição  •  ④ eventos e páginas.',((1,86,190),(2,654,312),(3,1204,131),(4,345,550)))
rows(y,[('Frequency / Gate','Frequency define a velocidade das pulsações. Gate regula a parte da pulsação em que a nota fica aberta.'),('Sequence 1–4','Seleciona a pista que aparece na grade e recebe gravação, Delete e Clear Track. A seleção de pista é separada de Play Lines.'),('Record / Beats / Rests','Record arma ou finaliza a escrita. Em Step, Beats/Rests cria pausa ou prolonga a nota mantida. Em tempo real, pode disparar a captura.'),('Delete / Clear Track','Delete remove o último evento em gravação Step. Clear Track apaga a pista selecionada. A grade é atualizada durante a edição.'),('Play / Stop / Reset','Play começa no início. Stop/Ready para ou arma o disparo pelo teclado quando está parado. Reset interrompe e volta ao início.'),('Loop / Follow Keys','Loop repete o padrão. Follow Keys permite transpor pela tecla tocada dentro da zona de disparo. Desligue para manter o tom gravado.'),('Event Page / Setup','Setas percorrem oito páginas de 16 eventos por pista. Setup abre os modos, as pistas habilitadas, as vozes e a zona do teclado.')]);end()
section('Setup do sequenciador','Abra SETUP na parte inferior de SEQ. As opções de reprodução não alteram as notas já gravadas.',[
 ('Rec Mode','Step registra cada gesto como etapa. Real Time registra sua execução quantizada pela Frequency.'),('Play Lines 1–4','Liga ou silencia cada pista durante a reprodução. Use para escutar o baixo sozinho ou combinar as quatro pistas.'),('Voice Assignment','Direciona as notas do sequenciador a Upper, Lower ou Both no modo Split. Em Single, a saída usa Upper; em Double, saem as duas camadas.'),('Key Set','Arma a escolha da nota de referência. Toque a tecla que deve reproduzir a sequência na altura gravada.'),('Seq Split','Arma o limite superior da zona de disparo. Toque a nota mais alta que deve disparar ou transpor. Acima do limite, as teclas ficam disponíveis para o instrumento.'),('Follow Keys','Com o LED ligado, uma tecla dentro da zona transpõe o padrão relativo à referência Key Set. Com o LED apagado, as notas mantêm a altura gravada.')],'SEQ',1)
y=page('Quatro pistas em Step','Exercício de sequenciador','Exemplo de oito pulsações. Use Frequency em torno de 8 Hz, Gate em 65% e LOOP ligado para praticar.')
y=prose(y,'<b>Prepare.</b> Em SETUP, selecione <b>Step</b>. Comece com as quatro Play Lines ligadas. Para separar as vozes por pista, escolha Split e atribua a pista 1 a Lower e as demais a Upper. Para ouvir sem transposição, desligue Follow Keys.')
grid=[['PISTA','1','2','3','4','5','6','7','8'],
 ['1 · Baixo','C2','—','C2','—','G2','—','G2','—'],
 ['2 · Motivo','C4','E♭4','G4','—','C4','E♭4','G4','—'],
 ['3 · Pulso','C5','—','C5','—','C5','—','C5','—'],
 ['4 · Resposta','—','G3','—','B♭3','—','G3','—','C4']]
ys=y
for ir,row in enumerate(grid):
 rect(44,y-27,507,26,'#ded0b9' if not ir else '#eee3d1' if ir%2 else '#f8f2e6')
 for k,v in enumerate(row):
  text(v,53 if not k else 170+(k-1)*47,y-6,110 if not k else 43,8.8,ink,'Bold' if not ir or not k else 'Body')
 y-=27
y-=15
y=rows(y,[('01  Grave a pista 1','Selecione 1, toque RECORD e insira C2. Solte a tecla e pressione BEATS / RESTS para colocar a pausa. Repita a ordem da tabela e toque RECORD para concluir.'),('02  Grave 2, 3 e 4','Selecione cada pista antes de armar RECORD. Para começar a pista 4 com silêncio, pressione BEATS / RESTS antes da primeira nota.'),('03  Corrija e escute','Se errar durante a gravação Step, use DELETE e volte ao passo correto. Para recomeçar toda a pista, selecione-a e toque CLEAR TRACK. Toque PLAY para ouvir.'),('04  Prolongue uma nota','Como variação, mantenha C2 pressionado e toque BEATS / RESTS. O próximo pulso prolonga a nota em vez de criar uma pausa. Conte a extensão no total de oito pulsações.')])
note(y,'<b>Legenda.</b> — = uma pulsação sem nota. A grade exibe eventos; uma nota ou pausa prolongada pode ocupar mais de uma pulsação.');end()
y=page('Grave em tempo real','Exercício de sequenciador','Use as pistas já gravadas como referência para substituir a resposta da pista 4 ao vivo.')
y=rows(y,[('01  Configure','Em SETUP, escolha <b>Real Time</b>. Deixe as pistas 1, 2 e 3 habilitadas e selecione 4 para gravar. Frequency define a resolução que você vai ouvir.'),('02  Arme','Toque RECORD e depois STOP / READY. Toque a primeira nota para iniciar. Para iniciar com silêncio, acione BEATS / RESTS em vez da primeira nota.'),('03  Execute','Toque uma nota de cada vez na pista 4. As outras linhas habilitadas tocam durante a captura. A duração é medida em pulsações e a grade se atualiza à medida que você toca.'),('04  Corte a captura','Pressione RECORD ou STOP / READY para concluir. Se precisar refazer a pista, selecione 4 e use CLEAR TRACK.'),('05  Faça a apresentação','Reative a pista 4 em Play Lines caso a tenha silenciado. Acione PLAY para ouvir o conjunto. Teste LOOP ligado e depois desligado.'),('06  Teste a transposição','Configure KEY SET com C3 e SEQ SPLIT conforme a extensão desejada. Com o padrão tocando e FOLLOW KEYS ligado, toque D3 dentro da zona para subir dois semitons. Desligue FOLLOW KEYS para recuperar o tom gravado.')])
note(y,'<b>Teste de transporte.</b> Sem LOOP, o LED de PLAY deve apagar no fim. Com LOOP, pressione PLAY novamente ou STOP / READY para parar.');end()
y=page('Notas e créditos','Referência','CFSynthex é um projeto independente de código aberto.')
y=prose(y,'<b>Interface não aparece.</b> Confira o suporte a plugins externos, a pasta inteira no SSD e se o pacote corresponde ao MPC. A textura, a foto e o ícone fazem parte da estrutura do app.',
 '<b>Sequência não soa.</b> Confirme se gravou eventos, se a pista está habilitada em Play Lines e se a atribuição de voz é compatível com a camada em uso. Use PLAY para iniciar diretamente.',
 '<b>Som salvo não aparece.</b> Confira o destino e se a gravação foi concluída. Se a posição já continha um programa, confirme a sobrescrita. A instalação precisa estar em uma mídia gravável.',
 '<b>Projeto e engine.</b> CFSynthex por chlfeijao / Synth Patch Vault. Projeto original do instrumento por Mario Maggi e Elka. Motor e banco baseados no <b>Scintilla para FM-1</b>, de Joakim Eriksson e contribuidores. A ROM do <b>Elka_Synthex_Emulator</b>, de pecostm32, foi usada na conferência dos presets.',
 '<b>Efeitos e interface.</b> Chris Johnson / Airwindows (TapeDelay2), Jatin Chowdhury / ChowDSP (BBD e Phaser), Julian Parker e Till Bovermann (Greyhole), GRAME e autores das bibliotecas Faust, Matt Friedman (foto de referência), inMusic (SDK MPC). Consulte CREDITOS.md e os avisos de licença do código.')
rows(y,[('Projeto','<link href="https://github.com/chlfeijao/CFSynthex" color="#9b582f">github.com/chlfeijao/CFSynthex</link>'),('Código-base','<link href="https://github.com/joakimeriksson/scintilla-fm1" color="#9b582f">github.com/joakimeriksson/scintilla-fm1</link>'),('Licença','GPL-3.0-only para o port. Os componentes de terceiros mantêm os avisos e as licenças próprias.')]);end()
y=page('Osciladores e ruído','Atlas visual','OSC 2 usa o mesmo princípio de OSC 1 e oferece os controles do segundo oscilador. NOISE tem seu próprio nível e cor.')
y=image(render('OSC 2'),y,'OSC 2 • selecione a camada antes de editar a forma de onda.')
image(render('NOISE'),y,'NOISE • experimente comparar White e Pink no mesmo nível.')
end()
y=page('Amplificador e LFO 2','Atlas visual','AMP ENV trabalha a amplitude. LFO 2 reúne uma segunda fonte de movimento e as rotas da alavanca.')
y=image(render('AMP ENV'),y,'AMP ENV • Attack, Decay, Sustain e Release em uma única seção.')
image(render('LFO 2'),y,'LFO 2 • escolha a forma e ajuste cada destino de modulação.')
end()
y=page('VST3 de desktop','Edição de teste','Os binários de Windows e macOS usam o mesmo motor de síntese. Os parâmetros aparecem no editor nativo da sua DAW.')
y=rows(y,[('Windows x64','Extraia o ZIP. Copie a pasta inteira <b>CFSynthex.vst3</b> para o diretório VST3 configurado na DAW. O local padrão costuma ser <b>C:\\Program Files\\Common Files\\VST3</b>.'),('macOS Intel e Apple Silicon','Copie <b>CFSynthex.vst3</b> para <b>~/Library/Audio/Plug-Ins/VST3</b>. O build de teste requer macOS 13 ou posterior e não tem notarização Apple.'),('Primeiro som','Solicite nova busca de plugins, carregue CFSynthex em uma faixa de instrumento e encaminhe MIDI para ela. Use o seletor de programas e o editor de parâmetros da DAW.'),('MIDI Learn','Ajuste o parâmetro de destino no editor da DAW. Acione MIDI Learn e mova o controlador MIDI CC. A DAW precisa encaminhar o CC para o instrumento. Use MIDI Clear para limpar as associações.'),('Crédito técnico','O VST3 usa o DISTRHO Plugin Framework, de Filipe Coelho e contribuidores. Consulte os créditos e a licença incluídos no pacote.')])
note(y,'<b>Escopo.</b> As 15 telas ilustradas neste manual pertencem ao MPC. Os VST3 foram compilados em Linux para teste em Windows e macOS.')
end()
pdf.save()
print(num,'páginas')
