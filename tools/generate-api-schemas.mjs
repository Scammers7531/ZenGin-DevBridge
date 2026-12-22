import fs from 'node:fs';

const catalog = JSON.parse(fs.readFileSync('docs/api-commands.json','utf8'));
const dialect = 'https://json-schema.org/draft/2020-12/schema';
const vector = {type:'array',items:{type:'number'},minItems:3,maxItems:3};
const envelope = {
  id:{type:'string',minLength:1,maxLength:80,pattern:'^[A-Za-z0-9._-]+$',not:{enum:['.','..']}},
  command:{type:'string'}, protocol_version:{const:1},
  expires_at_unix_ms:{type:'integer',minimum:1}
};
const commonResponse = {
  id:{type:'string'},command:{type:'string'},protocol_version:{type:'integer'},
  plugin_version:{type:'string'},ok:{type:'boolean'},error_code:{type:'string'},error:{type:'string'}
};
// Common observed fields with stable JSON shapes; other fields stay open.
const commonFields = {
  available:{type:'boolean'},found:{type:'boolean'},world_ready:{type:'boolean'},
  input_released:{type:'boolean'},world_matched:{type:'boolean'},target_reached:{type:'boolean'},
  count:{type:'integer'},offset:{type:'integer'},limit:{type:'integer'},total:{type:'integer'},
  duration_ms:{type:'integer'},distance:{type:'number'},distance_moved:{type:'number'},
  reason:{type:'string'},name:{type:'string'},results:{type:'array'},items:{type:'array'},
  events:{type:'array'},choices:{type:'array'}
};
// Optional response fields. The engine may omit fields when objects are unavailable.
const responses = {
  ping:{plugin:'string',world_ready:'boolean',stage:'integer',capabilities:{type:'object',properties:{
    read_only:{type:'object',additionalProperties:{type:'boolean'}},
    mutating:{type:'object',additionalProperties:{type:'boolean'}},config_valid:{type:'boolean'}
  },additionalProperties:true}},
  game_state:{world_ready:'boolean'}, player_state:{position:vector},
  vob:{found:'boolean'}, npc_search:{matches_scanned:'integer',results:{type:'array',items:{type:'object',properties:{name:{type:'string'},vob_id:{type:'string'},position:vector,health:{type:'integer'},dead:{type:'boolean'}},additionalProperties:true}}},
  raycast:{hit:'boolean'}, camera_restore:{override_active:'boolean',restored:'boolean',camera_ai_restored:'boolean'},
  camera_set:{override_active:'boolean',position:vector,look_at:vector},
  test_setup:{action:'string',confirmed:'boolean',ledger_size:'integer',ledger:'array'},
  save_status:{last_operation:{type:['object','null']}}, events_read:{events:'array'},
  combat_status:{active:'boolean'}, player_move:{input_released:'boolean',distance_moved:'number',reason:'string'},
  player_walk_to:{input_released:'boolean',distance_moved:'number',reason:'string'},
  player_navigate:{input_released:'boolean',distance_moved:'number',reason:'string',
    navigation:{type:'object',properties:{
      obstacle_samples:{type:'integer',minimum:0},avoidance_steps:{type:'integer',minimum:0},
      observed_traversal_states:{type:'array',items:{type:'string',enum:['jump','climb','swim','dive']}},
      doors_opened:{type:'integer',minimum:0},obstacle_detours:{type:'integer',minimum:0},
      goal_occupied:{type:'boolean'},arrival_corrections:{type:'integer',minimum:0},passage:{type:['object','null']}
    },additionalProperties:true}}
};
const field = value => typeof value === 'string' ? {type:value} : value;
function requestSchema(c) {
  const properties = {...envelope,...c.parameters,command:{const:c.name}};
  const schema = {type:'object',properties,required:['id','command',...c.required],additionalProperties:true};
  Object.assign(schema,c.constraints||{});
  if(c.name==='camera_set') schema.anyOf=[{required:['look_at']},{required:['target_vob']}];
  if(c.name==='test_setup') {
    schema.allOf = Object.entries(c.variants).map(([action,variant])=>({
      if:{properties:{action:{const:action}},required:['action']},
      then:variant
    }));
  }
  return schema;
}
const request = {$schema:dialect,title:'DevBridge protocol 1 requests',oneOf:catalog.commands.map(requestSchema)};
const response = {$schema:dialect,title:'DevBridge protocol 1 responses',oneOf:[...catalog.commands.map(c=>{
  // Observed fields are optional because engine state and action variants affect their presence.
  const observed = Object.fromEntries((c.response_fields_observed||[]).map(k=>[k,c.response_types?.[k]||commonFields[k]||{}]));
  const specific = {...observed,...Object.fromEntries(Object.entries(responses[c.name]||{}).map(([k,v])=>[k,field(v)]))};
  return {type:'object',properties:{...commonResponse,...specific,command:{const:c.name},protocol_version:{const:1}},
    required:['id','command','protocol_version','plugin_version','ok'],additionalProperties:true,
    allOf:[{if:{properties:{ok:{const:false}}},then:{required:['error_code','error']}}]};
}),{
  title:'Error for an unrecognized command',type:'object',
  properties:{...commonResponse,command:{type:'string',minLength:1,maxLength:64,
    not:{enum:catalog.commands.map(c=>c.name)}},protocol_version:{const:1},ok:{const:false}},
  required:['id','command','protocol_version','plugin_version','ok','error_code','error'],additionalProperties:true
}]};
const outputs = {'docs/schemas/request.schema.json':request,'docs/schemas/response.schema.json':response};
fs.mkdirSync('docs/schemas',{recursive:true});
for(const [path,value] of Object.entries(outputs)) {
  const content=JSON.stringify(value,null,2)+'\n';
  if(process.argv.includes('--check')) {
    if(!fs.existsSync(path)||fs.readFileSync(path,'utf8').replace(/\r\n/g,'\n')!==content) {
      console.error('Stale schema: '+path); process.exitCode=1;
    }
  } else fs.writeFileSync(path,content);
}
