import fs from 'node:fs';
import {inspectNative} from './native-contract.mjs';

const read = p => fs.readFileSync(p,'utf8').replace(/\r/g,'');
const catalog = JSON.parse(read('docs/api-commands.json'));
const native = inspectNative();
const plugin = read('src/Plugin.ipp');
const mut = plugin.slice(plugin.indexOf('json mutating = {'),plugin.indexOf('json result = {{"read_only"'));
const mutating = new Set([...mut.matchAll(/\{"([a-z_]+)",/g)].map(m=>m[1]));
mutating.delete('player_control'); // capability umbrella, not a dispatch route
const query = read('client/powershell/Query-DevBridge.ps1');
const runner = read('client/powershell/Invoke-DevBridgeTestSequence.ps1');
const quoted = s => new Set([...s.matchAll(/'([a-z_]+)'/g)].map(m=>m[1]));
const queryNames = quoted(query.match(/\[ValidateSet\(([^)]*)\)\]/)?.[1]||'');
const runnerNames = quoted(runner.match(/\$script:SupportedCommands\s*=\s*@\(([\s\S]*?)\)/)?.[1]||'');
const policy = read('client/powershell/DevBridge.IpcPolicy.ps1');
const runnerRead = quoted(policy.match(/\$script:ReadOnlyCommands\s*=\s*@\(([\s\S]*?)\)/)?.[1]||'');
const docs = ['docs/API.md','docs/API.en.md'].map(read);
const names = new Set(native.dispatch.keys());
const same = (a,b) => JSON.stringify([...a].sort())===JSON.stringify([...b].sort());
// Shared handlers read fields that are rejected or unused for particular commands.
const sharedOnly = {
  combat_attack:['direction','wait_for_attack','wait_for_attack_timeout_ms','weapon_type'],
  combat_block:['direction','weapon_type'], combat_dodge:['weapon_type'],
  weapon_draw:['direction','wait_for_attack','wait_for_attack_timeout_ms'],
  weapon_sheath:['direction','target_vob_id','wait_for_attack','wait_for_attack_timeout_ms','weapon_type'],
  player_move:['target','waypoint','tolerance'],
  player_walk_to:['direction','keys','native_jump','expect_body_state','expect_mana_decrease',
    'ladder_pause_after_ms','ladder_pause_ms','ladder_reverse_after_ms','ladder_vob_id'],
  inventory_equip:['amount'], inventory_unequip:['amount'],
  raycast_batch:['center','radius_x','radius_z','spacing','down_range','include_bbox'],
  surface_grid:['probes','default_flags']
};

// Fields that the native handler requires only for one action, mode or direction. The generated
// schemas and tests/Invoke-ApiAccessibilityTests.ps1 cover these conditions.
const conditionallyRequired = {
  monitor:['symbols','target','names'], player_move:['keys','expect_body_state','ladder_vob_id'],
  player_walk_to:['direction','keys','expect_body_state','ladder_vob_id'],
  test_setup:['hour','minute','value','guild','talent','skill'],
  item_inspect:['vob_id'], container_transfer:['instance_id']
};
// Overloaded helpers that read no request parameters.
const knownOverloads = new Set([]);

function validate(entries) {
  const errors=[];
  const actual = new Set(entries.map(c=>c.name));
  for(const name of native.overloads) if(!knownOverloads.has(name)) errors.push('Unreviewed overload in native sources: '+name);
  if(actual.size!==entries.length) errors.push('Duplicate catalog commands');
  for(const [label,set] of [['native dispatch',names],['PowerShell query',queryNames],['sequence runner',runnerNames]])
    if(!same(actual,set)) errors.push(label+' differs: '+[...new Set([...actual,...set])].filter(n=>actual.has(n)!==set.has(n)).join(', '));
  const caps = new Set([...native.capabilities.keys()].filter(n=>n!=='player_control'));
  if(!same(actual,caps)) errors.push('Capabilities differ from catalog');
  // Monitoring changes a watch; screenshots write a file. The runner requires opt-in.
  const expectedRead=new Set(entries.filter(c=>c.capability_group==='read_only' &&
    !['monitor','screenshot'].includes(c.name)).map(c=>c.name));
  if(!same(expectedRead,runnerRead)) errors.push('Runner read-only policy differs from catalog');
  for(const c of entries) {
    const cap=native.capabilities.get(c.name);
    if(!cap) continue;
    if(!same(new Set(c.permissions||[]),new Set(cap.permissions))) errors.push(c.name+': permission mismatch');
    if(c.capability_group!==(mutating.has(c.name)?'mutating':'read_only')) errors.push(c.name+': capability group mismatch');
    const observed=native.parameters(c.name);
    for(const [key,v] of Object.entries(observed)) {
      if(sharedOnly[c.name]?.includes(key)) continue;
      const p=c.parameters?.[key];
      if(!p) { errors.push(c.name+': missing parameter '+key); continue; }
      if(c.name==='test_setup' && key==='value') continue; // action-specific types and bounds
      // monitor has two native forms with different duration bounds and defaults.
      for(const bound of ['minimum','maximum','default'])
        if(!(c.name==='monitor' && (key==='duration_ms' || (key==='target_type' && bound==='default'))) &&
           v[bound]!==undefined && p[bound]!==v[bound]) errors.push(c.name+'.'+key+': '+bound+' differs from native');
      if(v.type && p.type && typeof p.type==='string' && v.type!==p.type &&
         !(v.type==='integer' && p.type==='number')) errors.push(c.name+'.'+key+': type differs from native');
    }
    for(const field of native.refusedWhenMissing(c.name)) {
      if(conditionallyRequired[c.name]?.includes(field) || c.required?.includes(field)) continue;
      errors.push(c.name+': native handler refuses a missing '+field+', but the catalog does not require it');
    }
    for(const field of c.required||[]) if(!(field in (c.example_request||{}))) errors.push(c.name+': example lacks required '+field);
    if(!c.description||!c.description_pl||!Array.isArray(c.required)) errors.push(c.name+': incomplete metadata');
    if(c.name==='monitor' && (!plugin.includes('if (request.contains("action"))') ||
      c.parameters.duration_ms.minimum!==100 || c.parameters.duration_ms.maximum!==300000))
      errors.push('monitor: conditional duration contract differs');
    if(c.name==='test_setup') {
      const actions=[...native.handlerParts(c.name).join('\n').matchAll(/action\s*==\s*"([a-z_]+)"/g)].map(m=>m[1]);
      if(!same(new Set(actions),new Set(c.parameters.action.enum))) errors.push('test_setup: action list differs');
      if(actions.some(a=>!['status','restore'].includes(a) && !c.variants[a])) errors.push('test_setup: missing action variant');
    }
    if(!same(new Set(c.response_fields_observed||[]),new Set(native.responseFields(c.name))))
      errors.push(c.name+': observed response fields differ from native scan');
    if(!same(new Set(c.observed_error_codes||[]),new Set(native.errorCodes(c.name))))
      errors.push(c.name+': observed error codes differ from native scan');
    const inferred=Object.fromEntries(Object.entries(native.responseTypes(c.name)).filter(([k])=>c.response_fields_observed?.includes(k)));
    if(JSON.stringify(c.response_types||{})!==JSON.stringify(inferred))
      errors.push(c.name+': inferred response types differ from native scan');
    for(const [i,doc] of docs.entries())
      if(!new RegExp('\\b'+c.name+'\\b').test(doc)) errors.push(c.name+': missing in API '+(i?'EN':'PL'));
  }
  return errors;
}
const errors=validate(catalog.commands);
if(catalog.protocol_version!==1) errors.push('Protocol version mismatch');
if(process.argv.includes('--self-test')) {
  for(const mutate of [
    a=>a.pop(), a=>a[0].permissions.push('allow_test_setup'),
    a=>{const c=a.find(x=>x.name==='npc_search');c.parameters.limit.maximum=999999;},
    a=>{const c=a.find(x=>x.name==='npc_search');delete c.parameters.limit;},
    ...['inventory_use','inventory_equip','inventory_unequip','item_drop','combat_engage','trade_transfer']
      .map(name=>a=>{a.find(x=>x.name===name).required=[];}),
    a=>{delete a.find(x=>x.name==='trade_transfer').example_request.side;},
    a=>{delete a.find(x=>x.name==='combat_engage').parameters.allow_block;}
  ]) {
    const copy=structuredClone(catalog.commands);mutate(copy);
    if(!validate(copy).length) errors.push('Negative test was not detected');
  }
}
if(errors.length) {console.error(errors.join('\n'));process.exitCode=1;}
else console.log('PASS: '+catalog.commands.length+' commands; dispatch, capabilities, permissions, parameters, clients and PL/EN references');
