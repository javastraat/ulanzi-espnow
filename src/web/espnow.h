/*
 * Ulanzi UniversalMesh
 * © 2026 PD2EMC · Built on UniversalMesh by Joerg Stephan, PD8JO
 *
 * Free for everyone, no commercial use without the written consent of PD2EMC.
 * See LICENSE: https://github.com/javastraat/ulanzi-espnow
 */
#pragma once
#include "styles.h"
#include "navigation.h"

// ── UniversalMesh page (/mesh): Home key, what to receive, RICs, messages ──
static const char PAGE_ESPNOW[] PROGMEM =
  "<!DOCTYPE html><html lang=\"en\">"
  "<head>"
  "<meta charset=\"utf-8\">"
  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
  "<title>Ulanzi UniversalMesh</title>"
  "<style>" COMMON_CSS "</style>"
  THEME_INIT_SCRIPT
  "</head><body>"
  NAV_BAR
  NAV_LIVE_MODAL
  R"html(
<div class="container"><div class="grid">

  <!-- Card 1: POCSAG RIC Settings -->
  <div class="card">
    <h3>POCSAG RIC Settings</h3>

    <div style="margin-bottom:14px">
      <div style="font-size:.82em;color:var(--text-muted);margin-bottom:5px">
        Time beacon RIC
        <span style="font-size:.9em;color:var(--text-muted)">— carries the clock sync message</span>
      </div>
      <input type="number" id="time-ric" min="0" max="2097151" value="224"
             style="width:100%;background:var(--bg-secondary);color:var(--text-color);
                    border:1px solid var(--border-color);border-radius:4px;
                    padding:5px 8px;font-size:1em;box-sizing:border-box">
    </div>

    <div style="margin-bottom:14px">
      <div style="font-size:.82em;color:var(--text-muted);margin-bottom:5px">
        Callsign RIC
        <span style="font-size:.9em;color:var(--text-muted)">— trailing digits are stripped before display</span>
      </div>
      <input type="number" id="call-ric" min="0" max="2097151" value="8"
             style="width:100%;background:var(--bg-secondary);color:var(--text-color);
                    border:1px solid var(--border-color);border-radius:4px;
                    padding:5px 8px;font-size:1em;box-sizing:border-box">
    </div>

    <div style="margin-bottom:14px">
      <div style="font-size:.82em;color:var(--text-muted);margin-bottom:5px">
        Excluded RICs
        <span style="font-size:.9em;color:var(--text-muted)">— never shown on display, comma-separated</span>
      </div>
      <input type="text" id="excl-rics" maxlength="191"
             placeholder="e.g. 224,208,200"
             style="width:100%;background:var(--bg-secondary);color:var(--text-color);
                    border:1px solid var(--border-color);border-radius:4px;
                    padding:5px 8px;font-size:.92em;font-family:monospace;box-sizing:border-box">
      <div style="font-size:.75em;color:var(--text-muted);margin-top:4px">Max 16 RICs. Digits and commas only.</div>
    </div>

    <div style="display:flex;align-items:center;justify-content:space-between;gap:10px">
      <span id="ric-status" style="font-size:.82em;color:#4caf50;min-height:1em"></span>
      <button onclick="saveRics()" class="btn btn-info">Save</button>
    </div>
  </div>

  <!-- Card 2: Protocol Modes -->
  <div class="card">
    <h3>Protocol Modes</h3>

    <!-- POCSAG — active -->
    <div style="display:flex;align-items:center;justify-content:space-between;
                padding:8px 0;border-bottom:1px solid var(--border-color)">
      <div>
        <div style="font-weight:600;font-size:.92em">POCSAG</div>
        <div style="font-size:.78em;color:var(--text-muted)">POCSAG pages via ESP-NOW</div>
      </div>
      <label class="switch">
        <input type="checkbox" id="tog-pocsag" onchange="saveMode()">
        <span class="slider"></span>
      </label>
    </div>

    <!-- DMR -->
    <div style="display:flex;align-items:center;justify-content:space-between;
                padding:8px 0;border-bottom:1px solid var(--border-color)">
      <div>
        <div style="font-weight:600;font-size:.92em">DMR</div>
        <div style="font-size:.78em;color:var(--text-muted)">Raw DMRD Homebrew via ESP-NOW</div>
      </div>
      <label class="switch">
        <input type="checkbox" id="tog-dmr" onchange="saveMode()">
        <span class="slider"></span>
      </label>
    </div>

    <!-- UniversalMesh -->
    <div style="display:flex;align-items:center;justify-content:space-between;
                padding:8px 0">
      <div>
        <div style="font-weight:600;font-size:.92em">UniversalMesh</div>
        <div style="font-size:.78em;color:var(--text-muted)">Messages and readings from the mesh</div>
      </div>
      <label class="switch">
        <input type="checkbox" id="tog-espnow2" onchange="saveMode()">
        <span class="slider"></span>
      </label>
    </div>

    <div style="padding-top:8px;border-top:1px solid var(--border-color);margin-top:4px">
      <div style="display:flex;align-items:center;gap:8px">
        <label style="font-size:.8em;color:var(--text-muted);white-space:nowrap">Exclude App IDs:</label>
        <input id="excl-appids" type="text" placeholder="e.g. 5,6"
               style="flex:1;min-width:0;padding:4px 6px;font-size:.82em;border:1px solid var(--border-color);border-radius:4px;background:var(--bg-card);color:var(--text)">
        <button onclick="saveExclAppIds()" class="btn btn-info" style="white-space:nowrap;flex-shrink:0">Save</button>
      </div>
      <div style="display:flex;justify-content:space-between;padding-top:4px">
        <span id="appid-status" style="font-size:.8em;color:#4caf50"></span>
        <span id="mode-status" style="font-size:.82em;color:#4caf50"></span>
      </div>
    </div>
  </div>

  <!-- Card 3: UniversalMesh Home channel -->
  <div class="card">
    <h3>UniversalMesh Home Channel</h3>
    <div style="font-size:.82em;color:var(--text-muted);margin-bottom:12px">
      With the Home key of your coordinator the clock uses UniversalMesh v2: its readings are encrypted and go only to
      your own coordinator, which it finds by itself. Without a key it uses v1.
    </div>
    <div class="metric" style="border-bottom:1px solid var(--border-color);margin-bottom:12px">
      <span class="metric-label">Status</span>
      <span class="metric-value" id="home-state">-</span>
    </div>
    <div style="margin-bottom:14px">
      <div style="font-size:.82em;color:var(--text-muted);margin-bottom:5px">Channel name
        <span style="font-size:.9em">— the same as on the coordinator</span></div>
      <input type="text" id="home-name" maxlength="23" value="home"
             style="width:100%;background:var(--bg-secondary);color:var(--text-color);
                    border:1px solid var(--border-color);border-radius:4px;
                    padding:5px 8px;font-size:1em;box-sizing:border-box">
    </div>
    <div style="margin-bottom:14px">
      <div style="font-size:.82em;color:var(--text-muted);margin-bottom:5px">Home key
        <span style="font-size:.9em">— 16 to 32 characters, stored only in this clock</span></div>
      <input type="password" id="home-key" maxlength="32" autocomplete="new-password"
             style="width:100%;background:var(--bg-secondary);color:var(--text-color);
                    border:1px solid var(--border-color);border-radius:4px;
                    padding:5px 8px;font-size:1em;box-sizing:border-box">
    </div>
    <div style="display:flex;align-items:center;justify-content:space-between;gap:10px">
      <span id="home-status" style="font-size:.82em;min-height:1em"></span>
      <span style="white-space:nowrap">
        <button onclick="saveHome(1)" class="btn btn-info" id="home-remove" style="display:none">Remove key</button>
        <button onclick="saveHome(0)" class="btn btn-info">Save</button>
      </span>
    </div>
  </div>

  <!-- Card 4: POCSAG Messages -->
  <div class="card">
    <h3>POCSAG Messages</h3>
    <div class="metric" style="border-bottom:1px solid var(--border-color);margin-bottom:8px">
      <span class="metric-label">Received</span>
      <span class="metric-value" id="poc-count">-</span>
    </div>
    <div id="poc-log"><span style="color:var(--text-muted);font-size:.85em">No messages yet.</span></div>
  </div>

  <!-- Card 5: UniversalMesh Messages -->
  <div class="card">
    <h3>UniversalMesh Messages</h3>
    <div class="metric" style="border-bottom:1px solid var(--border-color);margin-bottom:8px">
      <span class="metric-label">Received</span>
      <span class="metric-value" id="v2-count">-</span>
    </div>
    <div id="v2-log"><span style="color:var(--text-muted);font-size:.85em">No messages yet.</span></div>
  </div>

  <!-- Card 6: Web Messages -->
  <div class="card">
    <h3>Web Messages</h3>
    <div class="metric" style="border-bottom:1px solid var(--border-color);margin-bottom:8px">
      <span class="metric-label">Received</span>
      <span class="metric-value" id="web-count">-</span>
    </div>
    <div id="web-log"><span style="color:var(--text-muted);font-size:.85em">No messages yet.</span></div>
  </div>

  <!-- Card 7: MQTT / HA Messages -->
  <div class="card">
    <h3>MQTT / HA Messages</h3>
    <div class="metric" style="border-bottom:1px solid var(--border-color);margin-bottom:8px">
      <span class="metric-label">Received</span>
      <span class="metric-value" id="hass-count">-</span>
    </div>
    <div id="hass-log"><span style="color:var(--text-muted);font-size:.85em">No messages yet.</span></div>
  </div>

</div></div>
)html"
  "<script>" COMMON_JS NAV_LIVE_JS "</script>"
  R"html(
<script>
(function init(){
  pollAll();
  setInterval(pollAll, 3000);
  function pollAll(){
    var TC='style="color:var(--text-muted);white-space:nowrap;width:1px;padding:4px 10px 4px 0;vertical-align:top;font-family:monospace"';
    var TL='style="color:var(--text-muted);white-space:nowrap;width:1px;padding:4px 10px 4px 0;vertical-align:top"';
    var TM='style="padding:4px 0;word-break:break-all;vertical-align:top"';
    fetch('/api/status').then(function(r){return r.json();}).then(function(d){
      document.getElementById('h1').textContent=d.hostname;
      document.getElementById('sub').textContent=d.ip;
      document.getElementById('poc-count').textContent=d.pocsag_count||0;
      renderLog('poc-log', d.pocsag_log||[], function(row){
        return '<td '+TC+'>'+(row.ts||'')+'</td>'
              +'<td '+TL+'>RIC '+row.ric+'</td>'
              +'<td '+TM+'>'+escHtml(row.msg)+'</td>';
      });
    }).catch(function(){});
    fetch('/api/espnow/home').then(function(r){return r.json();}).then(function(d){
      document.getElementById('home-state').textContent=
        d.state==2?'v2, connected to '+d.coordinator:d.state==1?'v2, searching for the coordinator...':'v1 (no Home key)';
    }).catch(function(){});
    fetch('/api/espnow/v2log').then(function(r){return r.json();}).then(function(d){
      document.getElementById('v2-count').textContent=d.count||0;
      renderLog('v2-log', d.log||[], function(row){
        return '<td '+TC+'>'+(row.ts||'')+'</td>'
              +'<td '+TL+'>App '+row.appId+'</td>'
              +'<td '+TM+'>'+escHtml(row.msg)+'</td>';
      });
    }).catch(function(){});
    fetch('/api/web/log').then(function(r){return r.json();}).then(function(d){
      document.getElementById('web-count').textContent=d.count||0;
      renderLog('web-log', d.log||[], function(row){
        return '<td '+TC+'>'+(row.ts||'')+'</td>'
              +'<td '+TL+'>Web</td>'
              +'<td '+TM+'>'+escHtml(row.msg)+'</td>';
      });
    }).catch(function(){});
    fetch('/api/hass/log').then(function(r){return r.json();}).then(function(d){
      document.getElementById('hass-count').textContent=d.count||0;
      renderLog('hass-log', d.log||[], function(row){
        return '<td '+TC+'>'+(row.ts||'')+'</td>'
              +'<td '+TL+'>HA</td>'
              +'<td '+TM+'>'+escHtml(row.msg)+'</td>';
      });
    }).catch(function(){});
  }
  function renderLog(elId, log, rowFn){
    var el=document.getElementById(elId);
    if(!log.length){
      el.innerHTML='<span style="color:var(--text-muted);font-size:.85em">No messages yet.</span>';
    } else {
      var html='<table style="width:100%;border-collapse:collapse;font-size:.85em">';
      for(var i=0;i<log.length;i++)
        html+='<tr style="border-bottom:1px solid var(--border-color)">'+rowFn(log[i])+'</tr>';
      html+='</table>';
      el.innerHTML=html;
    }
  }
  function escHtml(s){
    return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
  }
  fetch('/api/espnow').then(function(r){return r.json();}).then(function(d){
    document.getElementById('time-ric').value=d.time_ric||224;
    document.getElementById('call-ric').value=d.call_ric||8;
    document.getElementById('excl-rics').value=(d.excl_rics||[]).join(',');
    document.getElementById('excl-appids').value=(d.excl_appids||[]).join(',');
    document.getElementById('home-name').value=d.home_name||'home';
    homeKeySet(d.home_key_set);
  }).catch(function(){});
  fetch('/api/espnow/modes').then(function(r){return r.json();}).then(function(d){
    document.getElementById('tog-pocsag').checked=d.pocsag;
    document.getElementById('tog-dmr').checked=d.dmr;
    document.getElementById('tog-espnow2').checked=d.espnow2;
  }).catch(function(){});
})();
function homeKeySet(set){
  document.getElementById('home-key').placeholder=set?'set, leave empty to keep it':'not set';
  document.getElementById('home-remove').style.display=set?'':'none';
}
function saveHome(remove){
  var key=document.getElementById('home-key');
  var body=remove?'remove=1':'name='+encodeURIComponent(document.getElementById('home-name').value)
                            +'&key='+encodeURIComponent(key.value);
  fetch('/api/espnow/home',{method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body})
  .then(function(r){return r.json();}).then(function(d){
    var s=document.getElementById('home-status');
    s.textContent=d.ok?'Saved \u2714':d.error;
    s.style.color=d.ok?'#4caf50':'#dc3545';
    if(d.ok){ key.value=''; homeKeySet(!remove); setTimeout(function(){s.textContent='';},2500); }
  }).catch(function(){});
}
function saveMode(){
  var body='pocsag='+(document.getElementById('tog-pocsag').checked?1:0)
          +'&dmr='+(document.getElementById('tog-dmr').checked?1:0)
          +'&espnow2='+(document.getElementById('tog-espnow2').checked?1:0);
  fetch('/api/espnow/modes',{method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body})
  .then(function(r){return r.json();}).then(function(d){
    var s=document.getElementById('mode-status');
    s.textContent=d.ok?'Saved \u2714':'Error';
    s.style.color=d.ok?'#4caf50':'#dc3545';
    setTimeout(function(){s.textContent='';},2000);
  }).catch(function(){});
}
function saveExclAppIds(){
  var excl=document.getElementById('excl-appids').value
    .replace(/[^0-9,]/g,'').replace(/,+/g,',').replace(/^,|,$/g,'');
  document.getElementById('excl-appids').value=excl;
  fetch('/api/espnow',{method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:'excl_appids='+encodeURIComponent(excl)})
  .then(function(r){return r.json();}).then(function(d){
    var s=document.getElementById('appid-status');
    s.textContent=d.ok?'\u2714':'Error';
    s.style.color=d.ok?'#4caf50':'#dc3545';
    setTimeout(function(){s.textContent='';},2000);
  }).catch(function(){});
}
function saveRics(){
  var excl=document.getElementById('excl-rics').value
    .replace(/[^0-9,]/g,'').replace(/,+/g,',').replace(/^,|,$/g,'');
  var body='time_ric='+encodeURIComponent(document.getElementById('time-ric').value)
          +'&call_ric='+encodeURIComponent(document.getElementById('call-ric').value)
          +'&excl_rics='+encodeURIComponent(excl);
  fetch('/api/espnow',{method:'POST',
    headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body})
  .then(function(r){return r.json();}).then(function(d){
    var s=document.getElementById('ric-status');
    s.textContent=d.ok?'Saved \u2714':'Error';
    s.style.color=d.ok?'#4caf50':'#dc3545';
    setTimeout(function(){s.textContent='';},2500);
  }).catch(function(){});
}
</script>
)html" PAGE_FOOTER "</body></html>";
