"""Create the externally editable patch maps from the instrument sources.
Run python3 Scripts/Build/maps.py [--check]. No third-party dependencies.
"""
import csv
import io
import json
import math
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[2]
files = {}
params = (root / 'Source/Parameters/Params.h').read_text()
unit = (root / 'Source/DSP/AnalogEngine/Unit.h').read_text()
layout = json.loads((root / 'Assets/PanelLayout/panel_layout.json').read_text())
version = re.search(r'project\(Matriarch VERSION ([\d.]+)', (root/'CMakeLists.txt').read_text())[1]
controls = {x['id']: x for x in layout['controls']}
assert len(controls) == len(layout['controls'])
canvas = dict(width=layout['width'], height=layout['height'], origin='top left', units='logical pixels')


def number(s):
    x = float(s)
    return int(x) if x.is_integer() else x


def write(name, **content):
    doc = dict(pluginVersion=version, generatedBy='Scripts/Build/maps.py', **content)
    files[root / 'Documentation' / (name + '.json')] = json.dumps(
        doc, ensure_ascii=False, indent=2, allow_nan=False) + '\n'


def ids(name):
    body = re.search(name + r'\[\]\s*=\s*\{([^}]+)\}', params)[1]
    return re.findall(r'"(\w+)"', body)


def constant(key):
    return int(re.search(r'\b' + key + r'\s*=\s*(\d+)', params)[1])


def where(c):
    return {k: c[k] for k in ['id', 'panel', 'x', 'y', 'hitbox']}


inputs, outputs = ids('inputs'), ids('outputs')
raw = re.search(r'Spec specs\[\]\s*=\s*\{(.*?)\};', params, re.S)[1]
specs = {k: tuple(number(x) for x in rest.split(','))
         for k, rest in re.findall(r'\{\s*"(\w+)"\s*,([^}]+)\}', raw)}
enum = re.search(r'enum Key\s*\{(.*?)\}', params, re.S)[1]
assert list(specs) + ['count'] == re.findall(r'\w+', enum)
analog = list(specs)[list(specs).index('analogAmount'):]
assert len(inputs) == 51 and len(outputs) == 35

# The CSV holds the technical annotations and the independently checked
# reference mapping. Layout and Params.h remain authoritative for IDs/positions.
ports_path = root / 'Research/ports.csv'
with ports_path.open() as f:
    rows = list(csv.DictReader(f))
assert {r['socket_id'] for r in rows} == {k for k,c in controls.items() if c['type']=='jack'}
assert len(rows) == len({r['reference_id'] for r in rows}) == 90
points = []
destinations = {}
for row in rows:
    c = controls[row['socket_id']]
    key = row['name']
    out = row['direction'] == 'output'
    assert c['name'] == ('+' if out else '-') + key
    source_ids = outputs if out else inputs
    index = source_ids.index(key)
    assert row['panel'] == c['panel']
    row.update(x=c['x'], y=c['y'])
    normal = row['normal']
    if row['signal']=='gate' or key in ('Velocity','KBVelocity','Wheel','Pressure','Expression','FilterEG','AmpEG','Amp1','Amp2'):
        voltage = [0,5]
    elif key.startswith('Att') and out:
        voltage = [-10,10]
    else:
        voltage = [-5,5]
    point = dict(id=key, socketId=c['id'], referenceId=row['reference_id'],
                 name=c['caption'] or key, module=row['module'], panel=c['panel'],
                 x=c['x'], y=c['y'], direction=row['direction'], dspIndex=index,
                 signal=row['signal'], nominalVolts=voltage, scale=row['scale'],
                 normal=None if out else normal, connect=row['on_patch'],
                 disconnect='remove this branch' if out else 'restore ' + normal,
                 restrictions='fan-out' if out else 'one driver per destination',
                 compatibleWith='all inputs' if out else 'all outputs')
    if not out:
        point.update(cableId='to-' + key, hostId='patch_' + key)
        destinations[key]=c
    if 'alternate' in c:
        point['altOutput']=c['alternate']
    points.append(point)

assert len(destinations)==len(inputs)
assert set(outputs)=={p['id'] for p in points if p['direction']=='output'}
assert sum(p['panel']=='front' for p in points)==74
stream=io.StringIO()
writer=csv.DictWriter(stream,fieldnames=list(rows[0]),lineterminator='\n')
writer.writeheader()
writer.writerows(rows)
files[ports_path]=stream.getvalue()
write('PATCH_POINTS', canvas=canvas, points=points, sourceIds=outputs, destinationIds=inputs,
      addressing='Cable endpoints use id and direction. All three output sockets of each MULT share a source. socketId is GUI-only.',
      voltageEvidence='Nominal virtual reference, not clipping levels or measured hardware limits. See Research/Hardware.md.',
      propagation='Each patch cable reads the preceding sample. Internal normal routes may be immediate.')

groups = {
    'Arp / Seq': 'mode tempo gate direction arpOct sequencer',
    'Keyboard': 'voices glide retrig velocity',
    'Modulation': 'rate vibrato modDepth pwm auxRate lfoShape pitchAssign',
    'Mixer': 'noise drive level1 level2 level3 level4',
    'Utilities': 'atten1 atten2 atten3',
    'Filters': 'cutoff res1 res2 spacing topology contour tracking',
    'Filter EG': 'fAttack fDecay fSustain fRelease',
    'Amp EG': 'aAttack aDecay aSustain aRelease',
    'Delay': 'time feedback mix spread ping',
    'Output': 'ampMode volume quality',
    'Analog Unit': ' '.join(analog),
    'Sync': 'sync',
}
modules = {key:g for g, keys in groups.items() for key in keys.split()}
units = dict(tempo='BPM',rate='Hz',auxRate='Hz',cutoff='Hz',vibrato='semitones',
             spacing='octaves',modDepth='octaves',contour='octaves',glide='s',time='s',
             pwm='duty offset',unitSeed='seed',dynamicSeed='seed',spread='delay ratio offset')
for key in specs:
    if re.fullmatch(r'(wave|oct|tune)\d',key):
        modules[key]='VCO '+key[-1]
        units[key]={'oct':'octaves','tune':'cents','wave':'index'}[key[:-1]]
    if re.fullmatch(r'(seq\dS|s)tep\d',key):
        modules[key]='Sequence'
        units[key]='semitones (-25 = rest)'
    if key.startswith(('ties','ratchets')):
        modules[key]='Sequence'
        units[key]='bitmask (LSB = step 1)'
    if key.endswith(('Attack','Release','Decay')):
        units[key]='s'
assert modules.keys()==specs.keys(),set(specs)-modules.keys()
labels = dict(mode=['KEYS','ARP','SEQ'],direction=['FWD','FW/BW','RND'],
              arpOct=['1','2','3'],voices=['1','2','4'],
              topology=['SERIES HP/LP','PARALLEL HP/LP','STEREO LP/LP'],
              ampMode=['AMP ENV','SPLIT','DRONE'],pitchAssign=['1 & 3','ALL','2 & 4'],
              lfoShape=['Sine','Triangle','Rising Saw','Falling Saw','Square','Stairs','Sample & Hold'],
              quality=['1x at 48 kHz','2x at 48 kHz','4x at 48 kHz'])
for k,v in specs.items():
    if v[3] and v[0:2] == (0,1):
        labels[k]=['Off','On']
    if k.startswith('wave'):
        labels[k]=['Triangle','Sawtooth','Square','Narrow Pulse']
    if k.startswith('oct'):
        labels[k]=["32'","16'","8'","4'","2'"]
labels['sequencer']=['1','2','3','4']
actions = dict(rest='Rest at current step',tie='Toggle tie bit',ratchet='Toggle ratchet bit',
               hold='Latch on-screen keys',play='Toggle audition',tap='Tap tempo',
               delayTap='Tap delay time',rear='Toggle rear panel',hide='Hide cables',
               clear='Clear cables',pitch='MIDI pitch bend (+/-12 semitones)',mod='MIDI CC1')
caption = dict(sync='SYNC ENABLE', topology='FILTER MODE')
physical = {}
for c in controls.values():
    if c['type'] in ('jack','led'):
        continue
    if c['parameter']:
        physical[c['parameter']] = c
    if c.get('alt'):
        physical[c['alt']] = c

# JUCE NormalisableRange::setSkewForCentre as used in PluginProcessor.cpp.
def parameter(key, bounds, module, c, choices, kind='parameters'):
    lo,hi,initial,step=bounds
    skew=1
    if not step and lo>0 and hi/lo>=100:
        skew=math.log(.5)/math.log((math.sqrt(lo*hi)-lo)/(hi-lo))
    display=caption.get(key, c.get('caption') if c and c.get('parameter')==key else None)
    item=dict(id=key,name=display or re.sub('([A-Z])',r' \1',key).strip(),
              module=module,type='integer' if step else 'number',minimum=lo,maximum=hi,
              default=initial,increment=step,unit=units.get(key,'index' if step else 'ratio'),
              scale='linear' if skew==1 else 'power',exponent=skew,
              normalizedDefault=((initial-lo)/(hi-lo))**skew,automation=True,
              persistence=['DAW',kind],position=where(c) if c else None)
    if choices:
        assert len(choices)==hi-lo+1
        item['enum']={lo+i:v for i,v in enumerate(choices)}
    if c and c.get('alt')==key:
        item['access']='Alt'
    elif not c:
        item['access']='settings or host' if key in analog else 'sequence editor or host'
    return item

all_params={key:parameter(key,b,modules[key],physical.get(key),labels.get(key)) for key,b in specs.items()}
old_in,old_out=constant('oldTargets'),constant('oldSources')
v2in,v2out=constant('v2Targets'),constant('v2Sources')
for i,key in enumerate(inputs):
    end=old_out if i<old_in else v2out if i<v2in else len(outputs)
    variants=[('patch_',outputs[:end])]
    if i<old_in:
        variants.append(('auxPatch_',outputs[old_out:v2out]))
    if i<v2in:
        variants.append(('rearPatch_',outputs[v2out:]))
    for prefix,sources in variants:
        name=prefix+key
        all_params[name]=parameter(name,(0,len(sources),0,1),'Routing',destinations[key],
                                   ['Off']+sources,'cables')
write('PARAMETER_MAP',canvas=canvas, parameters=list(all_params.values()),
      domains='Inclusive min/max. increment=0 means continuous. Enumerations use raw values. Null position means no dedicated panel control.',
      toNormalized='((value-minimum)/(maximum-minimum))^exponent',
      fromNormalized='minimum+(maximum-minimum)*normalized^(1/exponent), then snap to nearest allowed step',
      precedence='For each input the first nonzero selector wins in order patch_, auxPatch_, rearPatch_. Native JSON uses cables instead of selector IDs.')

vco_dsp = [
    'triangle BLAMP, pivot = 0.5 + symmetry',
    '2*phase-1, BLEP at wrap',
    'pulse BLEP, duty = clamp(0.50 + PWM, 0.05, 0.95)',
    'pulse BLEP, duty = clamp(0.15 + PWM, 0.05, 0.95)']
lfo_dsp=['sin(2*pi*phase)', '1-4*abs(phase-0.5)', '2*phase-1', '1-2*phase',
         'phase<0.5 ? 1 : -1', 'floor(phase*8)/3.5-1','hold one noise value per cycle']


def clock(angle):
    total = round(angle*2) % 720
    return f'{total//60 or 12}:{total%60:02d}'


def conversion(c, p):
    lo, hi, skew = p['minimum'], p['maximum'], p['exponent']
    key=p['id']
    if c['type']=='toggle':
        order={'topology':[0,2,1], 'mode':[1,2,None]}.get(key, list(range(lo,hi+1)))
        result=dict(positions=dict(zip(('left','centre','right'), order)), labels=p['enum'])
        if key=='mode':
            result['exception']='KEYS (0) shares the left position with ARP. REC is a transient arm state over SEQ (2).'
        return result
    if c['type']=='slider':
        return dict(topY=c['y']-65,bottomY=c['y']+65,value='(bottomY-y)/130')
    if c['type']=='pad':
        return dict(states=p['enum'])
    if 'angles' in c:
        positions=[]
        assert len(c['angles'])==hi-lo+1==len(c['symbols'])
        for i,(angle,(dx,dy,symbol)) in enumerate(zip(c['angles'],c['symbols'])):
            assert abs(math.degrees(math.atan2(dx,-dy))-angle)<1e-4
            positions.append(dict(enumValue=i+lo,index=i,name=p['enum'][i+lo],
                                  normalized=i/(hi-lo), angleDegrees=angle,clock=clock(angle),
                                  symbol=symbol,symbolX=c['x']+dx,symbolY=c['y']+dy))
        return dict(detents=positions)
    travel=c['angle']
    samples=[]
    for a in sorted(set([-travel/2,travel/2]+[i for i in range(-180,181,15) if abs(i)<travel/2])):
        u=.5+a/travel
        samples.append(dict(clock=clock(a), angleDegrees=a,normalized=round(u,8),
                            value=round(lo+(hi-lo)*u**(1/skew),9)))
    return dict(travelDegrees=travel,normalized='0.5+angleDegrees/travelDegrees',samples=samples)


hardware=[]
waves=[]
for c in controls.values():
    kind=c['type']
    if kind=='led':
        continue
    key=c['parameter']
    entry=dict(**where(c),type=kind,label=c.get('caption') or caption.get(key,c['name'].upper()))
    if kind=='jack':
        entry.update(port=c['name'][1:],direction='output' if c['name'][0]=='+' else 'input')
    elif key:
        p=all_params[key]
        entry.update(parameter=key,scale=p['scale'],exponent=p['exponent'],
                     conversion=conversion(c,p))
        if c.get('alt'):
            entry['altParameter']=c['alt']
        if key.startswith('wave') or key=='lfoShape':
            formulas=lfo_dsp if key=='lfoShape' else vco_dsp
            for row in entry['conversion']['detents']:
                waves.append(dict(**row,parameter=key,frame=None,dsp=formulas[row['index']]))
    else:
        entry['action']=actions[c['name']]
    hardware.append(entry)
orientation='Clockwise from 12 o’clock in degrees. Read the centre of the printed symbol, not the edge.'
write('WAVEFORM_MAP', canvas=canvas, orientation=orientation,
      rendering='Vector pointer, no filmstrip. Phase in [0,1).', waveforms=waves)
write('HARDWARE_CONTROL_MAP', canvas=canvas, orientation=orientation,controls=hardware,
      evidence='Layout of the plugin based on front photo and jack inventory. Clock readings approximate physical knob positions. Electrical tapers and calibration unverified.',
      otherControls='Alt functions, MIDI mappings and unit settings are software features. See PARAMETER_MAP.json and Research/Hardware.md.')

# Read the coefficients that scale the first instance of each independent
# component. Address groups are mirrored in Unit::Slot, with indices from 1.
engine=(root/'Source/DSP/AnalogEngine/Engine.h').read_text()
coefficients = {key:value for value,key in re.findall(
    r'([.\d]+)\s*\*\s*(?:unit\.)?dev\((?:Unit::)?(\w+)', unit + engine)}
groups=[
    ('VCO',4,['offset','tracking','duty','amplitude','symmetry']),
    ('Mixer',1,['mixerBias','mixerGain','coupling']),
    ('EG',2,['envRC','envScale','envCurve']),
    ('Ladder',2,['ladderCut','ladderLoop','ladderPair']),
    ('Channel',2,['vcaSlope','vcaScale','bbdRate','bbdLoss','bbdBW','outScale','outPole'])]
coefficients['tracking']=re.search(r'([.\d]+)\s*\*\s*octaves\s*\*\s*dev\(tracking',unit)[1]
metric=dict(offset='cents',tracking='cents/octave',duty='duty offset',symmetry='triangle pivot offset',
            mixerBias='bias offset',envCurve='attack headroom offset')
slots=[]
for module,instances,keys in groups:
    for i in range(instances):
        for k in keys:
            span=number(coefficients[k])
            slots.append(dict(address=len(slots)+1,module=module,instance=i+1,
                              component=k,fullScaleDeviation=[-span,span],
                              units=metric.get(k,'fractional change'),evidence='provisional'))
assert len(slots)==int(re.search(r'\bslots\s*=\s*(\d+)',unit)[1])
streams={}
for k,base,offset in re.findall(r'(\w+)(?:\[i\])?(?:\.noise)?\.state\s*=\s*stream\(seed,\s*(\d+)(\s*\+\s*i)?\)',unit):
    n=1 if not offset else 4 if k in ('slow','fast','attack') else 2
    streams[k]=list(range(int(base),int(base)+n))
assert len(streams)==11
write('ANALOG_ENGINE_MAP',algorithmVersion=int(re.search(r'unsigned version\s*=\s*(\d+)',unit)[1]),
      implementation='Source/DSP/AnalogEngine/Unit.h and Engine.h',
      controls=[dict(id=k,minimum=specs[k][0],maximum=specs[k][1],default=specs[k][2],
                     step=specs[k][3],evidence='plugin setting') for k in analog],
      manufacturing=dict(seed='unitSeed',slots=slots,multiplier='analogAmount*tolerance',
          distribution='Approximately triangular on [-1,1], (low16-high16)/65535 of stream(unitSeed,address)',
          stream='mixBits(seed XOR (0x9e3779b9 * address)) OR 1, uint32. See Unit.h for the v1 hash.',
          correlations=['envRC is shared by the stages of one envelope',
                        'A VCO shares its tracking and offset across waveforms',
                        'The two stereo channels have separate component slots'],
          recalibrate='Remove VCO offset and tracking error only. Retain manufacturing seed.',
          unitChangeMs=50),
      performance=dict(seed='dynamicSeed in deterministic mode, per-preparation seed otherwise',
          distribution='Independent xorshift32 streams, shifts 13,17,5. Uniform draws in [-1,1).',
          addresses=streams, evidence='experimental modelling limits, not measured',
          commonDrift='0.45 cents shared by all four VCOs',
          independentDrift='2.5 cents slow + 0.16 cents fast per VCO. Filtered targets. All drift scales with analogAmount*pitchDrift.',
          perNote='±2 cents * analogAmount*pitchVariance per assigned pitch and strike, smoothed',
          bbdClock='±0.00045 * analogAmount fractional per channel',
          additionalNoise='analogAmount*circuitNoise. Mixer, VCA and BBD streams independent of musical noise.'),
      persistent='DAW stores all settings. Presets store a reference unit. Normal recall retains current unitSeed and recalibrate.',
      transient='Oscillator phases, capacitor states, signal history, PRNG progress, assignment, current wander, pitch offsets and BBD contents.')
for path,data in files.items():
    if '--check' in sys.argv:
        if path.read_text()!=data:
            raise SystemExit(f'Stale map: {path}')
    else:
        path.write_text(data)
print(f'{len(specs)} sound settings, {len(all_params)} host parameters, {len(points)} sockets, '
      f'{len(waves)} waveform detents, {len(slots)} deviations')
