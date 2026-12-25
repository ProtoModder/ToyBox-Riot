"""Fixed, in-memory fixtures. No socket, injected payload, account or device."""
import json

HELLO='{"msg": "connect", "version":"1", "support":["1"]}'

def run(Session):
    steps=[]
    def check(name,value):
        steps.append([name,bool(value)])
    client=Session()
    def exchange(payload):
        return client.process(json.loads(json.dumps(payload)))[1]
    hello=exchange(json.loads(HELLO))[0]
    check('Firmware connect frame accepted',hello['msg']=='connected')
    # Test the LAN policy independently of the fictional client's offline state.
    register=dict(msg='method',method='registerPrinter',id='registerPrinter:1',
                  params=['fixture-hardware','fixture-device','',1,327,'fixture'])
    denial=exchange(register)[0]
    check('Registration refused without returning identity data',
          'error' in denial and 'result' not in denial and client.registration_seen)
    # Client-side fixture only. Never served to a socket or returned in the UI.
    offline_reply={'msg':'result','id':'registerPrinter:1',
                   'result':{'id':'fixture-device','name':'Bench Alpha'}}
    # A bench model of the UI, not a firmware emulator or OEM acceptance test.
    def bench_read(reply):
        if reply.get('id')!=register['id'] or reply.get('msg')!='result' or 'error' in reply:
            return None
        obj=reply.get('result')
        if not isinstance(obj,dict) or set(obj)!={'id','name'} or obj['id']!='fixture-device':
            return None
        return obj['name']
    check('Offline client accepts the matching fixture and rejects mismatched replies',
          bench_read(offline_reply)=='Bench Alpha' and bench_read(denial) is None and
          bench_read(dict(offline_reply,id='other')) is None)
    # Start a separate session for frames that could follow an authorized registration.
    client=Session()
    exchange(json.loads(HELLO))
    sub=dict(msg='sub',id='print_req_id',name='print_req_id',params=[1])
    check('Empty publication ready without sending jobs',
          exchange(sub)==[dict(msg='ready',subs=['print_req_id'])] and client.snapshot()['subscribed'])
    state={'connected':True,'build':327,'spversion':1,'hardware_id':'fixture-only'}
    answer=exchange(dict(msg='method',method='setHWState',id='setHWState:2',params=[state]))
    check('Status parsed with three allowed fields and a correlated reply',
          client.health==dict(connected=True,build=327,spversion=1) and
          answer==[dict(msg='result',id='setHWState:2',result={}),dict(msg='updated',methods=['setHWState:2'])])
    check('Two-way heartbeat',exchange({'msg':'ping'})==[{'msg':'pong'}] and
          exchange({'msg':'pong'})==[])
    restricted=['getConnToken','checkForUpdate','load_print_data','pausePrint','resumePrint']
    check('Pairing, updates and printer controls declined',
          all('error' in exchange(dict(msg='method',method=op,id=op+':3',params=[]))[0] for op in restricted))
    check('Subscription closed',exchange(dict(msg='unsub',id='print_req_id'))==
          [dict(msg='nosub',id='print_req_id')] and not client.snapshot()['subscribed'])
    client=Session()
    check('Reconnect starts with no prior state',
          exchange(json.loads(HELLO))[0]['session']!=hello['session'] and
          client.snapshot()==dict(registration_seen=False,subscribed=False,health={},report_time=None))
    return dict(steps=steps,passed=sum(ok for _,ok in steps))

if __name__=='__main__':
    from bridge import Session
    output=run(Session)
    for title,ok in output['steps']:
        print('PASS' if ok else 'FAIL',title)
    raise SystemExit(int(output['passed']!=len(output['steps'])))
