import fs from 'node:fs';

// Static inspection only. The native handlers remain authoritative for validation.
export function inspectNative(root = '.') {
  const files = ['src/Plugin.ipp','src/Diagnostics.ipp','src/Lifecycle.ipp',
    'src/VisualDiagnostics.ipp','src/AudiovisualDiagnostics.ipp','src/NavigationRuntime.ipp','src/ScriptDiagnostics.ipp'];
  const sources = files.map(f => fs.readFileSync(root + '/' + f, 'utf8').replace(/\r/g, ''));
  const plugin = sources[0];
  const functions = new Map();
  for (const source of sources) {
    const re = /^(?:[\w:<>,*&]+[ \t]+)+([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:const\s*)?\{\s*$/gm;
    for (const m of source.matchAll(re)) {
      const end = source.indexOf('\n}', m.index + m[0].length);
      if (end >= 0 && !functions.has(m[1])) functions.set(m[1], source.slice(m.index, end + 2));
    }
  }
  const cap = plugin.slice(plugin.indexOf('json readOnly = {'), plugin.indexOf('json result = {{"read_only"'));
  const flags = {
    allowCameraControl:'allow_camera_control',allowPlayerControl:'allow_player_control',
    allowMenuControl:'allow_menu_control',allowSaveOperations:'allow_save_operations',
    allowDialogueControl:'allow_dialogue_control',allowWorldInteractions:'allow_world_interactions',
    allowCombatControl:'allow_combat_control',allowTestSetup:'allow_test_setup',
    allowScriptTracing:'allow_script_tracing',allowScenarioStart:'allow_scenario_start'
  };
  const capabilities = new Map();
  for (const m of cap.matchAll(/\{"([a-z_]+)",\s*([^}]+)\}/g)) {
    capabilities.set(m[1], {permissions: [...m[2].matchAll(/settings\.(\w+)/g)]
      .map(x => flags[x[1]]).filter(Boolean).sort(), expression:m[2].trim()});
  }
  const dispatch = new Map();
  const branches = [...plugin.matchAll(/^            (?:\} else if|if) \((command == "[a-z_]+"(?:\s*\|\|\s*command == "[a-z_]+")*)\) \{/gm)];
  for (let i=0;i<branches.length;i++) {
    const condition=branches[i];
    const names = [...condition[1].matchAll(/command == "([a-z_]+)"/g)].map(m=>m[1]);
    const body = plugin.slice(condition.index+condition[0].length, branches[i+1]?.index ?? condition.index+condition[0].length+500);
    for (const name of names) dispatch.set(name, body);
  }
  function parameters(body, depth, seen) {
    const result = {};
    const add = (name, value={}) => { result[name] = {...value, ...result[name]}; };
    for (const m of body.matchAll(/boundedRequestInt\(\s*request,\s*"(\w+)",\s*([^,\n]+),\s*(-?\d+),\s*(-?\d+)\)/g))
      add(m[1], {type:'integer',...(/^-?\d+$/.test(m[2].trim())?{default:+m[2]}:{}),minimum:+m[3],maximum:+m[4]});
    for (const m of body.matchAll(/boundedRequestInt\(\s*request,\s*"(\w+)",/g)) add(m[1],{type:'integer'});
    for (const m of body.matchAll(/boundedRequestFloat\(\s*request,\s*"(\w+)",\s*([^,\n]+),\s*(-?\d+(?:\.\d+)?)f?,\s*(-?\d+(?:\.\d+)?)f?\)/g))
      add(m[1],{type:'number',...(/^-?\d+(?:\.\d+)?f?$/.test(m[2].trim())?{default:Number(m[2].trim().replace(/f$/,''))}:{}),minimum:+m[3],maximum:+m[4]});
    for (const m of body.matchAll(/boundedRequestFloat\(\s*request,\s*"(\w+)",/g)) add(m[1],{type:'number'});
    for (const m of body.matchAll(/request\.value\(\s*"([\w]+)",\s*([^)]*?)\)/g)) {
      const d=m[2].trim();
      const type = /^(true|false)$/.test(d) ? 'boolean' : /^-?\d+$/.test(d) ? 'integer' :
        /^-?\d+\.\d+f?$/.test(d) ? 'number' : /^(std::string|")/.test(d) ? 'string' : undefined;
      let value;
      if(type==='boolean') value=d==='true';
      else if(type==='integer'||type==='number') value=Number(d.replace(/f$/,''));
      else if(d==='std::string{}') value='';
      else if(type==='string') value=d.match(/"([^"\\]*)"/)?.[1];
      if (type) add(m[1],{type,...(value!==undefined?{default:value}:{})});
    }
    for (const m of body.matchAll(/request(?:\.contains\(|\.at\(|\[)"(\w+)"/g)) add(m[1]);
    for (const name of Object.keys(result)) {
      for (const [type, probe] of Object.entries({string:'is_string',boolean:'is_boolean',array:'is_array',object:'is_object',number:'is_number',integer:'is_number_integer'})) {
        if (new RegExp('request(?:\\["'+name+'"\\]|\\.at\\("'+name+'"\\))\\.'+probe+'\\(').test(body))
          result[name].type=type;
      }
    }
    if (depth) for (const m of body.matchAll(/\b([A-Za-z_]\w*)\([^;\n]*?\brequest\b/g)) {
      const fn=m[1];
      if (!seen.has(fn) && functions.has(fn)) {
        const next=new Set(seen); next.add(fn);
        for (const [key,value] of Object.entries(parameters(functions.get(fn),depth-1,next))) add(key,value);
      }
    }
    for (const key of ['id','command','protocol_version','expires_at_unix_ms']) delete result[key];
    return result;
  }
  function handlerParts(name) {
    const body=dispatch.get(name)||'';
    const parts=[body];
    for (const m of body.matchAll(/\b(?:result\s*=\s*)?([A-Za-z_]\w*)\([^;\n]*?\brequest\b/g))
      if(functions.has(m[1])) parts.push(functions.get(m[1]));
    for (const m of body.matchAll(/\bresult\s*=\s*([A-Za-z_]\w*)\s*\(/g))
      if(functions.has(m[1])) parts.push(functions.get(m[1]));
    return parts;
  }
  function responseFields(name) {
    const parts=handlerParts(name);
    const fields=new Set();
    for(const part of parts) {
      for(const m of part.matchAll(/\bresult\["(\w+)"\]\s*=/g)) fields.add(m[1]);
      for(const m of part.matchAll(/(?:\breturn\s+|\bresult\s*=\s*)(?:json)?\{\{([\s\S]*?)\}\s*;/g)) {
        // Only top-level pairs, ignoring nested initializer lists.
        const segment='{{'+m[1]+'}'; let depth=0, quoted=false, escaped=false;
        for(let i=0;i<segment.length;i++) {
          const ch=segment[i];
          if(quoted) {if(escaped) escaped=false; else if(ch==='\\') escaped=true; else if(ch==='"') quoted=false; continue;}
          if(ch==='"') {quoted=true; continue;}
          if(ch==='{') {
            depth++;
            if(depth===2) {
              const key=segment.slice(i+1).match(/^\s*"(\w+)"\s*,/);
              if(key) fields.add(key[1]);
            }
          } else if(ch==='}') depth--;
        }
      }
    }
    for(const key of ['ok','id','command','protocol_version','plugin_version','error','error_code']) fields.delete(key);
    return [...fields].sort();
  }
  function errorCodes(name) {
    return [...new Set(handlerParts(name).flatMap(part =>
      [...part.matchAll(/\bfail\("([a-z_]+)"/g)].map(m=>m[1])))].sort();
  }
  return {capabilities,dispatch,responseFields,errorCodes,parameters: name => parameters(dispatch.get(name)||'',3,new Set())};
}
