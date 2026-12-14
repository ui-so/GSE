import copy
import http.client
import json
from pathlib import Path
import subprocess
import tempfile
import threading
import time
import unittest
from server import Server, Store, validate


def sample():
    return dict(schema_version=1, type='world_snapshot', project_id='test', session_id='one', sequence=1,
                active_world_id='village', paused=False, worlds=[dict(world_id='village', village_id='village',
                kind='village', name='한글 마을', phase='daily', simulated=True,
                counts=dict(npc_total=1, npc_active=1, monster_alive=2, monster_total=3, wildlife=4),
                npcs=[dict(entity_id='1', name='<script>한글</script>', state='idle', behavior='생업',
                           reaction='stay', service='cleric', active=True, recorded=False,
                           position=dict(x=1.5, y=-2))])])


class Tests(unittest.TestCase):
    def test_duplicate_listener(self):
        server = Server(0)
        try:
            with self.assertRaises(OSError):
                duplicate = Server(server.server_port)
                duplicate.server_close()
        finally:
            server.server_close()

    def test_schema(self):
        validate(sample())
        for change in [lambda s:s.update(schema_version=2),
                       lambda s:s['worlds'][0]['counts'].update(npc_total=5),
                       lambda s:s['worlds'][0]['counts'].update(monster_alive=4),
                       lambda s:s['worlds'][0]['npcs'][0]['position'].update(x=float('nan')),
                       lambda s:s['worlds'].append(copy.deepcopy(s['worlds'][0]))]:
            value=sample();change(value)
            with self.assertRaises(ValueError):validate(value)

    def test_resident_routines(self):
        value=sample();npc=value['worlds'][0]['npcs'][0]
        npc.update(occupation='등대지기',biography='신중한 주민',routine=4,schedule_visit=6,facing=2,
                   walking_speed_mps=1.35,goal=dict(x=3,y=5))
        validate(value)
        npc['facing']=7
        validate(value)
        for key,bad in [('routine',9),('facing',8),('walking_speed_mps',float('nan')),
                        ('schedule_visit',-1),('goal',dict(x=0,y=float('inf')))]:
            invalid=copy.deepcopy(value);invalid['worlds'][0]['npcs'][0][key]=bad
            with self.assertRaises(ValueError):validate(invalid)

    def test_atmosphere(self):
        value=sample();world=value['worlds'][0]
        world['atmosphere']=dict(mood='calm',calm=90,fear=10,trust=70,hope=75,
                                known_rumor_mask=1,walking=0,idle=1,talking=0,frozen=0,deliveries=[])
        validate(value)
        for key,bad in [('fear',101),('hope',float('nan')),('mood','unknown'),('known_rumor_mask',16)]:
            invalid=copy.deepcopy(value);invalid['worlds'][0]['atmosphere'][key]=bad
            with self.assertRaises(ValueError): validate(invalid)

    def test_story_v2(self):
        value=sample();value['story']=dict(version=2,stage='hunt_road',step=1,steps=17,objective='숲길 마물',
            contracts_completed=0,contract_kills=1,reward_coins=0,family_rescued=0,carrying_supplies=False,
            repeatable_contract=False,companion_state='playful',disaster_kind='none')
        validate(value)
        for key,bad in [('step',18),('contract_kills',3),('family_rescued',3),('carrying_supplies',1),
                        ('companion_state','dead_pet'),('disaster_kind','secret_culprit')]:
            invalid=copy.deepcopy(value);invalid['story'][key]=bad
            with self.assertRaises(ValueError): validate(invalid)

    def test_story_v3(self):
        value=sample();value['story']=dict(version=3,stage='hwi_fading',step=32,steps=35,objective='검 공격',
            contracts_completed=2,contract_kills=2,reward_coins=25,family_rescued=1,carrying_supplies=False,
            repeatable_contract=False,companion_state='wary',disaster_kind='crystal_network_rapid',
            core_health=24,hwi_fade=.7,journal_pages=6,clusters_remaining=0,people_unlocked=True,ending=False)
        validate(value)
        expanded=copy.deepcopy(value);expanded['story'].update(step=51,steps=51)
        validate(expanded)
        forest=copy.deepcopy(value);forest['story'].update(step=56,steps=56)
        validate(forest)
        expanded['story']['step']=52
        with self.assertRaises(ValueError):validate(expanded)
        for key,bad in [('steps',50),('step',36),('hwi_fade',float('nan')),('hwi_fade',1.1),('core_health',97),
                        ('journal_pages',7),('clusters_remaining',4),('ending',1),('family_rescued',2)]:
            invalid=copy.deepcopy(value);invalid['story'][key]=bad
            with self.assertRaises(ValueError):validate(invalid)

    def test_sessions_order_and_stale(self):
        store=Store();data=sample()
        self.assertEqual(store.receive(data),202)
        self.assertEqual(store.receive(data),409)
        other=copy.deepcopy(data);other['project_id']='other-project'
        self.assertEqual(store.receive(other),202)
        self.assertEqual(len(store.snapshot()['sessions']),2)
        key=('test','one');tick,stamp,body=store.sessions[key]
        store.sessions[key]=(tick-6,stamp,body)
        self.assertTrue(store.snapshot()['sessions'][0]['stale'])
        newer=copy.deepcopy(data);newer['sequence']=2;newer['worlds'][0]['phase']='warning'
        self.assertEqual(store.receive(newer),202)
        self.assertFalse(store.snapshot()['sessions'][0]['stale'])
        self.assertEqual(store.snapshot()['sessions'][0]['snapshot']['worlds'][0]['phase'],'warning')

    def test_http(self):
        server=Server(0);thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
        try:
            def request(method,path,body=None,headers=None):
                c=http.client.HTTPConnection('127.0.0.1',server.server_port,timeout=2)
                c.request(method,path,body,headers or {});r=c.getresponse();result=r.status,r.read();c.close();return result
            status,body=request('POST','/api/snapshots',json.dumps(sample()).encode(),{'Content-Type':'application/json'})
            self.assertEqual(status,202)
            self.assertEqual(request('POST','/api/snapshots','{}',{'Content-Type':'text/plain'})[0],415)
            self.assertEqual(request('POST','/api/snapshots','{',{'Content-Type':'application/json'})[0],400)
            self.assertEqual(request('GET','/api/state',headers={'Origin':'https://external.invalid'})[0],403)
            self.assertEqual(request('GET','/../server.py')[0],404)
            self.assertEqual(request('POST','/api/snapshots','{}',{'Content-Type':'application/json','Content-Length':'3000000'})[0],413)
            self.assertEqual(request('GET','/api/state',headers={'Host':'external.invalid'})[0],403)
            self.assertIn('한글 마을',request('GET','/api/state')[1].decode())
            self.assertIn('월드 모니터',request('GET','/')[1].decode())
        finally:server.shutdown();server.server_close();thread.join()


def integration(exe, output):
    output.mkdir(parents=True,exist_ok=True)
    server=Server(8765)
    thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
    try:
        with tempfile.TemporaryDirectory() as cwd:
            process=subprocess.Popen([str(exe),'--monitor-test'],cwd=cwd)
            deadline=time.monotonic()+45;messages={}
            try:
                while time.monotonic()<deadline:
                    state=server.store.snapshot()
                    for session in state['sessions']:
                        snapshot=session['snapshot'];messages[snapshot['sequence']]=snapshot
                    if process.poll() is not None:break
                    time.sleep(.1)
                if process.poll() is None:raise AssertionError('producer timeout')
                assert process.returncode==0,process.returncode
            finally:
                if process.poll() is None:process.kill();process.wait()
        assert len(messages)>=8, len(messages)
        phases={m['worlds'][2]['phase'] for m in messages.values()}
        assert phases=={'daily','warning','evacuation','stillness'},phases
        assert any(m['active_world_id']=='first_level' for m in messages.values())
        assert all(not m['worlds'][0]['simulated'] for m in messages.values() if m['active_world_id']=='first_level')
        for m in messages.values():
            validate(m);v=m['worlds'][0]
            assert m['story']['version']==3 and m['story']['steps']==56
            villages=[w for w in m['worlds'] if w['kind']=='village']
            assert len(villages)==5
            assert all(w['counts']['npc_total']==13 and len(w['npcs'])==13 for w in villages)
            assert sum(w['counts']['npc_total'] for w in villages)==65
            wild=next(w for w in m['worlds'] if w['world_id']=='wilderness')
            assert wild['counts']['monster_alive']==100 and wild['counts']['wildlife']==15
            assert all('atmosphere' in w for w in villages)
        ordered=sorted(messages.values(),key=lambda m:m['sequence'])
        assert ordered[0]['worlds'][1]['atmosphere']['known_rumor_mask']==0
        assert ordered[-1]['worlds'][1]['atmosphere']['known_rumor_mask']>0
        assert any(w['atmosphere']['deliveries'] for w in ordered[-1]['worlds'] if w['kind']=='village')
        assert any(n['courier'] and n['current_village']!=n['home_village'] for m in messages.values() for w in m['worlds'] for n in w['npcs'])
        assert any(n['state']=='frozen' for m in messages.values() for n in m['worlds'][0]['npcs'])
        (output/'received-snapshots.json').write_text(json.dumps(list(messages.values()),ensure_ascii=False,indent=2),encoding='utf-8')
        print(f'PASS: {len(messages)} real C++ snapshots, 5 villages x 20 NPCs, 100 corridor mobs, local moods, physical rumor receipts, 15 wildlife, four phases and world switch')
    finally:server.shutdown();server.server_close();thread.join()


def story_integration(exe,output):
    output.mkdir(parents=True,exist_ok=True)
    server=Server(0)
    thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
    try:
        with tempfile.TemporaryDirectory() as cwd:
            process=subprocess.Popen([str(exe),f'--story-monitor-test={server.server_port}'],cwd=cwd)
            deadline=time.monotonic()+120;messages={}
            try:
                while time.monotonic()<deadline:
                    for session in server.store.snapshot()['sessions']:
                        snapshot=session['snapshot'];messages[snapshot['sequence']]=snapshot
                    if process.poll() is not None:break
                    time.sleep(.1)
                if process.poll() is None:raise AssertionError('story producer timeout')
                assert process.returncode==0,process.returncode
            finally:
                if process.poll() is None:process.kill();process.wait()
        ordered=sorted(messages.values(),key=lambda m:m['sequence'])
        assert len(ordered)>=16,len(ordered)
        for message in ordered:validate(message)
        stories=[m['story'] for m in ordered]
        for message in ordered:
            villages=[w for w in message['worlds'] if w['kind']=='village']
            assert [w['counts']['npc_total'] for w in villages]==[13]*5
        for name in ['마렌','리네','테오','엘리안','바르크','로한','노아']:
            positions=set()
            for message in ordered:
                for world in message['worlds']:
                    for npc in world['npcs']:
                        if name in npc['name']:positions.add((npc['position']['x'],npc['position']['y']))
            assert len(positions)==1,(name,positions)

        assert stories[0]['step']==0 and stories[-1]['step']==56
        assert all(s['version']==3 and s['steps']==56 for s in stories)
        assert {'shore_watch_marks','harbor_gift_tags','forest_shelter_board',
                'archive_crystal_setting','mine_shift_board'} <= {s['stage'] for s in stories}
        assert any(s['disaster_kind']=='ordinary_signs' for s in stories)
        assert any(s['disaster_kind']=='crystal_network_rapid' for s in stories)
        assert any(s['stage']=='escort_miel' and s['family_rescued']==0 for s in stories)
        assert stories[-1]['family_rescued']==1 and stories[-1]['journal_pages']==6
        assert stories[-1]['contracts_completed']==7 and stories[-1]['reward_coins']==45
        assert stories[-1]['core_health']==0 and stories[-1]['hwi_fade']==1
        assert stories[-1]['ending'] and not stories[-1]['repeatable_contract']
        (output/'story-snapshots.json').write_text(json.dumps(ordered,ensure_ascii=False,indent=2),encoding='utf-8')
        print(f'PASS: {len(stories)} real v3 story snapshots: five regions, physical rescue, six records, crystals, Hwi fade and final ending')
    finally:server.shutdown();server.server_close();thread.join()


def reconnect(exe, output):
    output.mkdir(parents=True,exist_ok=True)
    server=None;thread=None
    with tempfile.TemporaryDirectory() as cwd:
        process=subprocess.Popen([str(exe),'--monitor-test'],cwd=cwd)
        try:
            time.sleep(3)
            server=Server(8765)
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            deadline=time.monotonic()+15;first=None
            while time.monotonic()<deadline:
                sessions=server.store.snapshot()['sessions']
                if sessions:first=sessions[0]['snapshot'];break
                time.sleep(.1)
            assert first and first['sequence']>1, 'late server recovery failed'
            server.shutdown();server.server_close();thread.join();server=None
            time.sleep(.7)
            server=Server(8765)
            thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
            process.wait(timeout=20)
            snapshots=server.store.snapshot()['sessions']
            assert process.returncode==0 and snapshots, 'server restart recovery failed'
            last=snapshots[0]['snapshot']
            assert last['sequence']>first['sequence']
            (output/'reconnect-report.txt').write_text(
                f"PASS: late server received sequence {first['sequence']}; restarted server received {last['sequence']}.\n",encoding='utf-8')
            print((output/'reconnect-report.txt').read_text())
        finally:
            if process.poll() is None:process.kill();process.wait()
            if server:server.shutdown();server.server_close();thread.join()


if __name__=='__main__':
    import sys
    if len(sys.argv)>1 and sys.argv[1]=='--story-integration':
        story_integration(Path(sys.argv[2]).resolve(),Path(sys.argv[3]).resolve())
    elif len(sys.argv)>1 and sys.argv[1]=='--reconnect':
        reconnect(Path(sys.argv[2]).resolve(),Path(sys.argv[3]).resolve())
    elif len(sys.argv)>1 and sys.argv[1]=='--integration':
        integration(Path(sys.argv[2]).resolve(),Path(sys.argv[3]).resolve())
    else:unittest.main()
