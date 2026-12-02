#!/usr/bin/env python3
"""Package only the ARM64 Melodee plugin, data and documentation; no installers."""
from pathlib import Path
import hashlib,json,zipfile,struct
r=Path(__file__).resolve().parents[1]
d=r/'dist';d.mkdir(exist_ok=True)
for old in d.glob('Verbal-Sample-*'):old.unlink()
binary=r/'build/aarch64/VerbalSample.so'
b=binary.read_bytes()
assert b[:4]==b'\x7fELF' and b[4]==2 and struct.unpack_from('<H',b,18)[0]==183
# Fallback parameter pages when Melodee's own-screen setting is off.
page_ids=[[24,1,2],[17,26,3],[5,6,25],[16,4,0],[20,12,15],[27,28,30],[8,29,9],[10,11,15],[22,13,12]]
names=['INPUT','TRACKING','SCALE','KEY','OSCILLATOR 1','OSCILLATOR 2','TONE AND TUNE','ENVELOPE','MIXER']
pagefile=json.dumps({'sample-pages':1,'plugin':{'vst2':'VbSm'},'pages':[{'name':name,'params':[{'id':str(i)} for i in ids]} for name,ids in zip(names,page_ids)]},indent=2).encode()+b'\n'
files={'Verbal Sample/VerbalSample.so':b,'Verbal Sample/VerbalSample.sample-pages.json':pagefile}
instrument=(r/'build/aarch64/VerbalInstrument.so').read_bytes()
assert instrument[:4]==b'\x7fELF' and struct.unpack_from('<H',instrument,18)[0]==183
files['Verbal Instrument/VerbalInstrument.so']=instrument
files['Verbal Instrument/VerbalInstrument.sample-pages.json']=json.dumps({'sample-pages':1,'plugin':{'vst2':'VbSi'},'pages':[{'name':name,'params':[{'id':str(i)} for i in ids]} for name,ids in [('OSCILLATOR 1',[20,12,15]),('OSCILLATOR 2',[27,28,30]),('TONE AND TUNE',[8,29,9]),('ENVELOPE',[10,11,15])]]},indent=2).encode()
for dest,source in [('LICENSE','LICENSE'),('INSTRUMENT-GUIDE.md','docs/INSTRUMENT-GUIDE.md'),('THIRD_PARTY.md','THIRD_PARTY.md'),('SAMPLE-SDK-LICENSE','vendor/sample-sdk/LICENSE')]:files['Verbal Instrument/'+dest]=(r/source).read_bytes()
for name,source in [('LICENSE' ,'LICENSE'),('USER-GUIDE.md','docs/USER-GUIDE.md'),('TEST-REPORT.md','docs/TEST-REPORT.md'),('THIRD_PARTY.md','THIRD_PARTY.md'),('SAMPLE-SDK-LICENSE','vendor/sample-sdk/LICENSE')]: files['Verbal Sample/'+name]=(r/source).read_bytes()
archive=d/'Verbal-Sample-0.2.1-mpc-sample.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for path,data in sorted(files.items()):
  info=zipfile.ZipInfo(path,(2026,12,2,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16;z.writestr(info,data)
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 assert z.read('Verbal Sample/VerbalSample.so')==b
 assert json.loads(z.read('Verbal Sample/VerbalSample.sample-pages.json'))['plugin']['vst2']=='VbSm'
for name,source in [('Verbal-Sample-0.2.1-User-Guide.md','docs/USER-GUIDE.md'),('Verbal-Sample-0.2.1-Test-Report.md','docs/TEST-REPORT.md')]: (d/name).write_bytes((r/source).read_bytes())
with zipfile.ZipFile(d/'Verbal-Sample-0.2.1-Previews.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in sorted((r/'preview').glob('*.png')):z.write(p,p.name)
(d/'SHA256SUMS.txt').write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for p in sorted(d.iterdir()) if p.is_file() and p.name!='SHA256SUMS.txt'))
print('Packaged ARM64 Melodee effect, guide, report, previews and checksums in dist/')
