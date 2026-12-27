import fs from 'node:fs';

// Static inspection only. The native handlers remain authoritative for validation.
export function inspectNative(root = '.') {
  const files = ['src/Plugin.ipp','src/Diagnostics.ipp','src/Lifecycle.ipp',
    'src/VisualDiagnostics.ipp','src/AudiovisualDiagnostics.ipp','src/NavigationRuntime.ipp','src/ScriptDiagnostics.ipp',
    'src/AutonomousCombatRuntime.ipp','src/PlayerInterfaces.ipp','src/ModdingDiagnostics.ipp'];
  const sources = files.map(f => fs.readFileSync(root + '/' + f, 'utf8').replace(/\r/g, ''));
  const plugin = sources[0];
  const functions = new Map();
  const overloads = new Set();
  for (const source of sources) {
    const re = /^(?:[\w:<>,*&]+[ \t]+)+([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:const\s*)?\{\s*$/gm;
    for (const m of source.matchAll(re)) {
      const end = source.indexOf('\n}', m.index + m[0].length);
      if (end < 0) continue;
      // Only the first body is inspected, so a second one must be known to the checker.
      if (functions.has(m[1])) overloads.add(m[1]);
      else functions.set(m[1], source.slice(m.index, end + 2));
    }
  }
  const cap = plugin.slice(plugin.indexOf('json readOnly = {'), plugin.indexOf('json result = {{"read_only"'));
  const flags = {
    allowCameraControl:'allow_camera_control',allowPlayerControl:'allow_player_control',
    allowMenuControl:'allow_menu_control',allowSaveOperations:'allow_save_operations',
    allowDialogueControl:'allow_dialogue_control',allowWorldInteractions:'allow_world_interactions',
    allowCombatControl:'allow_combat_control',allowTestSetup:'allow_test_setup',
    allowScriptTracing:'allow_script_tracing',allowScenarioStart:'allow_scenario_start',
    allowScriptConditions:'allow_script_conditions'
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
  // Commands of PlayerInterfaces.ipp have one handler each. Most answer after their effect was
  // observed, so the call is written here in the form that the scans below follow.
  const interfaceCommands = new Set();
  const table = functions.get('playerInterfaceCommand') || '';
  for (const m of table.matchAll(/command == "([a-z_]+)"\)\s*(?:result = |return )?(\w+)\(/g)) {
    interfaceCommands.add(m[1]);
    dispatch.set(m[1], 'result = '+m[2]+'(request);');
  }
  functions.delete('playerInterfaceCommand');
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
    for (const m of body.matchAll(/readFlag\("(\w+)"/g)) add(m[1],{type:'boolean'});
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
    if (interfaceCommands.has(name))
      for (const part of parts.slice(1))
        for (const m of part.matchAll(/\b([A-Za-z_]\w*)\(request\b/g))
          if (functions.has(m[1]) && !parts.includes(functions.get(m[1]))) parts.push(functions.get(m[1]));
    return [...new Set(parts)];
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
  // Fields whose absence is refused as invalid_request. Conditions on other parameters are not
  // evaluated here; the checker lists those cases explicitly.
  function refusedWhenMissing(name) {
    const result = new Set();
    for (const part of handlerParts(name))
      for (const m of part.matchAll(/if \(((?:(?!\bfail\()[^;{])*)\)\s*(?:\{\s*)?fail\("invalid_request"/g))
        for (const field of m[1].matchAll(/!request\.contains\("(\w+)"\)/g)) result.add(field[1]);
    return [...result].sort();
  }
  function errorCodes(name) {
    return [...new Set(handlerParts(name).flatMap(part =>
      [...part.matchAll(/\bfail\("([a-z_]+)"/g)].map(m=>m[1])))].sort();
  }
  function responseTypes(name) {
    const observed = new Map();
    for (const part of handlerParts(name)) {
      const variables = new Map();
      const infer = raw => {
        const x=raw.trim();
        if (x==='nullptr' || x==='json(nullptr)') return 'null';
        const conditional=x.match(/^.+?\s\?\s(.+?)\s:\s(.+)$/);
        if (conditional) {
          const a=infer(conditional[1]), b=infer(conditional[2]);
          if (a && b) return [...new Set([...a.split('|'),...b.split('|')])].sort().join('|');
        }
        const wrapped=x.match(/^json\((.*)\)$/);
        if (wrapped) return infer(wrapped[1]);
        // These helpers have stable JSON container shapes in the native source.
        if (/^(?:vec|matrixJson|dialogueScreenTextLines|dialogueGameConversationTextLines|visualFindingsJson)\(/.test(x)) return 'array';
        if (/^(?:vobReference|vobSummary|waypointSummary|combatNpcSummary|playerProgressionJson)\(/.test(x)) return 'null|object';
        if (/^(?:runtimePerformanceSnapshot|bodyStateJson|characterSupport|rayResult|dialogueStateResponse)\(/.test(x)) return 'object';
        if (/^(?:dialogueTopicName|dialogueViewText|dialogueViewTextSource|dialogueViewLines|activeMenuName)\(/.test(x)) return 'string';
        if (/^controlKeysDown\(\)$/.test(x)) return 'integer';
        if (/^(?:distanceBetween|std::chrono::duration<double, std::milli>\(.*\)\.count)\(/.test(x)) return 'number';
        if (/^(?:cameraControl\.(?:overrideActive)|w\.active|scriptTraceActive|scriptTracePreparing|runtimeEventRecording|runtimeHumanCombatTraceEnabled)$/.test(x)) return 'boolean';
        if (/^(?:w\.(?:kind|reason)|cameraControl\.lastScenarioName|scriptTraceStopReason|settings\.scenarioRequestSymbol)$/.test(x)) return 'string';
        if (/^(?:w\.(?:samples|dropped)|w\.changes\.size\(\)|runtimeEventCapacity|runtimeEventsDropped|nextRuntimeEventId - 1|nextCombatDamageEventId - 1|scriptTraceData\.(?:totalCalls|maxDepth|droppedFunctions|droppedHits|unbalancedExits)\(\)|scriptTraceSymbolCount|cameraControl\.lastScenarioDispatched)$/.test(x)) return 'integer';
        if (/^std::move\((\w+)\)$/.test(x)) {
          const moved=x.match(/^std::move\((\w+)\)$/); return variables.get(moved[1]);
        }
        if (/^(true|false)$/.test(x) || /^static_cast<bool>/.test(x) || /(?:!=|==)\s*(?:nullptr|0)$/.test(x)) return 'boolean';
        if (/^"/.test(x) || /^(?:std::string|transcode|vobNameUtf8|className|std::to_string)\s*[(\{]/.test(x)) return 'string';
        if (/^-?\d+$/.test(x) || /\.size\(\)$/.test(x) || /^static_cast<(?:int|unsigned|std::uint\w+)>/.test(x)) return 'integer';
        if (/^-?\d+\.\d+f?$/.test(x) || /^static_cast<(?:float|double)>/.test(x)) return 'number';
        if (/^json::array\(/.test(x) || /^vec\(/.test(x)) return 'array';
        if (/^json::object\(/.test(x) || /^\{\{/.test(x)) return 'object';
        const moved=x.match(/^std::move\((\w+)\)$/); if(moved) return variables.get(moved[1]);
        return variables.get(x);
      };
      for (const m of part.matchAll(/\b(bool|int|float|double|std::string|json|auto)\s+(\w+)\s*=\s*([^;\n]+)/g)) {
        const type=({bool:'boolean',int:'integer',float:'number',double:'number','std::string':'string'})[m[1]]||infer(m[3]);
        if(type) variables.set(m[2],type);
      }
      const add=(key,type)=>{if(!observed.has(key)) observed.set(key,new Set());observed.get(key).add(type||'?');};
      for(const m of part.matchAll(/\bresult\["(\w+)"\]\s*=\s*([^;\n]+)/g)) add(m[1],infer(m[2]));
      // Parse top-level pairs of returned JSON initializers, respecting nested expressions.
      for(const m of part.matchAll(/(?:\breturn\s+|\bresult\s*=\s*)(?:json)?\{\{/g)) {
        let depth=1, start=-1, quoted=false, escaped=false;
        for(let i=m.index+m[0].length-1;i<part.length && depth;i++) {
          const ch=part[i];
          if(quoted) {if(escaped) escaped=false; else if(ch==='\\') escaped=true; else if(ch==='"') quoted=false; continue;}
          if(ch==='"') {quoted=true;continue;}
          if(ch==='{') {depth++;if(depth===2) start=i+1;}
          else if(ch==='}') {
            if(depth===2 && start>=0) {
              const pair=part.slice(start,i).match(/^\s*"(\w+)"\s*,\s*([\s\S]*)$/);
              if(pair) add(pair[1],infer(pair[2])); start=-1;
            }
            depth--;
          }
        }
      }
    }
    return Object.fromEntries([...observed].filter(([k,v])=>!v.has('?')&&!['ok','id','command','protocol_version','plugin_version','error','error_code'].includes(k))
      .sort(([a],[b])=>a.localeCompare(b)).map(([k,v])=>{
        const types=[...new Set([...v].flatMap(t=>t.split('|')))].sort();
        return [k,{type:types.length===1?types[0]:types}];
      }));
  }
  return {capabilities,dispatch,overloads,refusedWhenMissing,handlerParts,responseFields,responseTypes,errorCodes,parameters: name => parameters(dispatch.get(name)||'',3,new Set())};
}
