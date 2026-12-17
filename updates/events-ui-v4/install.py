from pathlib import Path
import json,hashlib,sys,os,tempfile
here=Path(__file__).resolve().parent
root=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else here.parent
mode=sys.argv[1] if len(sys.argv)>1 else 'check'
assert mode in ['check','apply','undo']
m=json.loads((here/'manifest.json').read_bytes())
assert set(m['files'])=={'interface.cpp','actions.cpp','events.cpp','event_brightness.h','events.h','alarm.cpp','alarm.h','lamp.cpp','lamp.h'}
backup=root/'backups/events-ui-v4'
statepath=backup/'state.json'
sha=lambda b:hashlib.sha256(b).hexdigest() if b is not None else None
def read(p):return p.read_bytes() if p.is_file() else None
def put(p,data):
 if data is None:
  if p.exists():p.unlink()
  return
 with tempfile.NamedTemporaryFile(dir=p.parent,delete=False) as f:f.write(data)
 try:os.replace(f.name,p)
 finally:Path(f.name).unlink(missing_ok=True)
state=json.loads(statepath.read_bytes()) if statepath.exists() else {}
todo={}
for name,h in m['files'].items():
 path=root/'project/src'/name;old=read(path);value=read(here/'payload'/name)
 assert sha(value)==h['after'],'Damaged payload '+name
 assert sha(old) in h['before']+[h['after']],'Local changes or wrong source '+name
 if mode=='undo':
  if not state:
   assert sha(old) in h['before'],'No rollback backup'
   continue
  if name not in state:
   assert sha(old) in h['before'],'Missing rollback state'
   continue
  assert state[name] in h['before'],'Invalid rollback state'
  value=read(backup/name)
  assert sha(value)==state[name],'Invalid backup '+name
 if old!=value:todo[name]=(old,value)
if mode=='check':print('Compatible; files pending',len(todo));sys.exit(0)
if mode=='apply' and todo:
 backup.mkdir(parents=True,exist_ok=True)
 for name,(old,new) in todo.items():
  if name in state:
   assert sha(read(backup/name))==state[name] and sha(old)==state[name],'Conflicting previous backup'
  else:
   assert not (backup/name).exists(),'Unexpected backup'
   if old is not None:
    with (backup/name).open('xb') as f:f.write(old)
   state[name]=sha(old)
 put(statepath,json.dumps(state).encode())
done=[]
try:
 for name,(old,new) in todo.items():
  path=root/'project/src'/name
  assert read(path)==old,'Source changed during install'
  put(path,new);done.append(name)
except BaseException:
 for name in reversed(done):put(root/'project/src'/name,todo[name][0])
 raise
print('OK',mode,len(done),'files. Rebuild with BUILD.cmd. Device unchanged.')
